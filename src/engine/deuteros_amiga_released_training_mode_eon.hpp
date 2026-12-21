#pragma once

#include "engine/deuteros_amiga_released_training_call_eon.hpp"
#include "engine/deuteros_amiga_turn_mode_dispatch_eon.hpp"

namespace eon {

// $23e3e calls the Training screen renderer at $2423c in mode 1.
// Admit the local coordinate and numeric branches used by the live screen.
[[nodiscard]] inline bool advance_deuteros_amiga_released_training_mode(
    const DeuterosTurnModeDispatchEon& dispatch, const DeuterosAmigaReleasedTrainingCallEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!dispatch.accepted || dispatch.original_execution_observed || dispatch.mode != 1
        || dispatch.target != 0x2423c || dispatch.stop_before_address != 0x23e3e
        || !deuteros_released_training_call_valid(call) || call.generation != graphics.generation
        || read(memory, 0x22d34, 2) != 1 || read(memory, 0x22d3a, 4) != 0x2423c
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1fe54, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x2423c, 0x5c, "a3d30b70af8fe18a1ca0aaad8ec7bd20e453ecce54ea8afb5868eb96e5898407")
        || !matches(memory, 0x2e438, 0x26, "9d3b4a854ab869f19ba03ed423a7df8f33b87e14f026e5fdc8b1f13b4ee47ee0")
        || !matches(memory, 0x24298, 0x32, "ebcb50ed93905aaeaf27c121f3c9b210b1da933018933c26b0cc0248b5ad709c")
        || !matches(memory, 0x1fe6c, 0x0e, "93c1d6525f0f3366074ede0064a68436dd42b1c03525880000d3a758499d3bb9")
        || !matches(memory, 0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee"))
        return false;
    const auto x = read(memory, 0x19dfc, 2), y = read(memory, 0x19dc6, 2);
    if (!x || !y || *x > 99 || *y > 99
        || !matches(memory, 0x241d4, 0x14, "b6ec5f527bf342a32edf657752e9c77b2ec29dcea2b04c57f6fcd638965d12de"))
        return false;
    const auto coordinate = [&](std::uint32_t index) -> std::optional<std::uint32_t> {
        if (!index) return 0;
        return read(memory, 0x197c4U + (index - 1U) * 8U, 1);
    };
    const auto cx = coordinate(*x), cy = coordinate(*y);
    if (!cx || !cy) return false;
    const auto flags = memory.read_linear_range(0x2e432, 3);
    const auto resource = read(memory, 0x19d54, 4);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto masks = memory.read_linear_range(0x1f8ec, 0x80);
    if (!flags || (((*flags)[0] | (*flags)[1] | (*flags)[2]) & 1U)
        || !resource || (*resource & 0xffffU) > 9999U || !font || !masks) return false;
    std::array<std::uint32_t, 4> values{*resource & 0xffffU, 0, 0, 0};
    std::array<bool, 4> draw{true, false, false, false};
    for (unsigned i = 1; i < 4; ++i) {
        const auto gate = read(memory, 0x19d64U + (i - 1U) * 2U, 2);
        const auto value = read(memory, 0x19d5aU + (i - 1U) * 2U, 2);
        if (!gate || !value || (!*gate && *value > 999U)) return false;
        draw[i] = !*gate;
        values[i] = *value;
    }
    constexpr std::array<std::uint32_t, 4> offsets{0x1047, 0xf11, 0xf19, 0xf21};
    constexpr std::array<std::uint32_t, 4> colors{15, 12, 8, 13};
    NativeRuntimeEffectBatch effects{"deuteros-released-training-mode-" + std::to_string(call.generation)
        + "-" + std::to_string(call.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    std::uint32_t cursor = 0;
    for (unsigned field = 0; field < 4; ++field) {
        if (!draw[field]) continue;
        const auto offset = offsets[field], count = field == 0 ? 4U : 3U;
        const auto position = graphics.display_base + offset;
        if (offset >= 0x1f40U || offset % 0x28U + count > 0x28U || offset / 0x28U + 8U > 200U)
            return false;
        auto value = values[field];
        std::array<std::uint8_t, 4> glyphs{' ', ' ', ' ', ' '};
        for (unsigned n = count; n > 0; --n) {
            glyphs[n - 1U] = static_cast<std::uint8_t>('0' + value % 10U);
            value /= 10U;
            if (!value) break;
        }
        for (unsigned col = 0; col < count; ++col)
            for (unsigned row = 0; row < 8; ++row)
                for (unsigned plane = 0; plane < 4; ++plane) {
                    const auto address = position + col + row * 0x28U + plane * 0x1f40U;
                    if (!memory.read_linear_range(address, 1)) return false;
                    const auto bits = (*font)[(static_cast<unsigned>(glyphs[col]) - 0x20U) * 8U + row];
                    const auto pixel = ((*masks)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                        | ((*masks)[colors[field] * 8U + plane * 2U + 1U] & bits);
                    add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
                }
        cursor = position + count;
    }
    add(0x241ce, MemoryTransferElementWidth::word, (0xfbU - *cx) & 0xffU);
    add(0x241d0, MemoryTransferElementWidth::word, (0xc9U - *cy) & 0xffU);
    add(0x241d2, MemoryTransferElementWidth::word, 0x29);
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f954);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    return memory.apply(effects).accepted;
}

} // namespace eon
