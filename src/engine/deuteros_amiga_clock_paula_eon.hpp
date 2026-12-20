#pragma once

#include "engine/deuteros_amiga_title_clock_service_eon.hpp"
#include <array>

namespace eon {

// Virtual register image for the bounded silent clock service. Unknown DMA
// bits remain unknown until a set/clear write establishes their value.
struct DeuterosClockPaulaRegisters {
    std::uint16_t dma = 0, dma_known = 0;
    struct Channel {
        std::uint32_t pointer = 0;
        std::uint16_t length = 0, period = 0, volume = 0;
    };
    std::array<Channel, 4> channels{};
    bool channels_known = false;
    std::uint64_t generation = 0, pulse = 0;
};

// Admit only zero controls and zero volumes. The source still writes all
// channel registers in this case, even though no PCM is audible.
[[nodiscard]] inline std::uint32_t advance_deuteros_clock_paula_silent(
    const DeuterosAmigaTitleClockStatusEonResult& status, NativeRuntimeMemory& memory,
    DeuterosClockPaulaRegisters& registers) {
    using namespace deuteros_action_button_detail;
    constexpr std::uint32_t stop = 0x3fdd0;
    if (!status.accepted || !status.eon_applied || !status.generation || !status.pulse
        || !matches(memory, 0x3fdb6, 0x6e, "cd60f177b850cdbba5db3dfe8b01be7107f597387fd721c55e578ff0857c78ee")
        || !matches(memory, 0x3fefe, 0x4e, "0adca3e8a2d05ec7d5314c542a4a51d2421b93eeea1790200e1170443765282a")
        || !matches(memory, 0x4001e, 0x4e, "0adca3e8a2d05ec7d5314c542a4a51d2421b93eeea1790200e1170443765282a")
        || !matches(memory, 0x4013e, 0x4e, "0adca3e8a2d05ec7d5314c542a4a51d2421b93eeea1790200e1170443765282a")
        || !matches(memory, 0x4025e, 8, "ea28f9679bcbfa584dae20b50ca96f1b621780d64545ae8b86144d7ed9f9eda0"))
        return stop;
    const auto mask = read(memory, 0x3f7be, 2);
    if (!mask || (*mask & 0x8000U) || read(memory, 0x3f7c0, 2) != 0) return stop;
    auto next = registers;
    for (unsigned i = 0; i < 4; ++i) {
        const auto base = 0x3f7c2U + 14U * i;
        const auto pointer = read(memory, base, 4), length = read(memory, base + 4, 2);
        const auto period = read(memory, base + 6, 2), volume = read(memory, base + 8, 2);
        const auto control = read(memory, base + 10, 2);
        if (!pointer || !length || !period || !volume || *volume || !control || *control) return stop;
        next.channels[i] = {*pointer, static_cast<std::uint16_t>(*length),
            static_cast<std::uint16_t>(*period), 0};
    }
    // DMACON uses bit 15 as set/clear. The second write is d0 XOR $800f.
    for (const auto value : {*mask, *mask ^ 0x800fU}) {
        const auto bits = static_cast<std::uint16_t>(value & 0x7fffU);
        next.dma_known |= bits;
        if (value & 0x8000U) next.dma |= bits;
        else next.dma &= static_cast<std::uint16_t>(~bits);
    }
    next.channels_known = true;
    next.generation = status.generation; next.pulse = status.pulse;
    const auto applied = memory.apply({"deuteros-clock-paula-return-" + std::to_string(status.generation)
        + "-" + std::to_string(status.pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return stop;
    registers = next;
    return 0x20478;
}

} // namespace eon
