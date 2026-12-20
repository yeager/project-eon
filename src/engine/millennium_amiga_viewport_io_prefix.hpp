#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_viewport_return.hpp"
#include "engine/millennium_amiga_viewport_setup_prefix.hpp"

namespace eon {

struct MillenniumAmigaViewportIoPrefix {
    std::array<MillenniumAmigaViewportSetupWrite, 5> writes;
    std::uint32_t custom_address, custom_instruction;
    std::uint16_t custom_value;
    std::uint32_t a0, a1, a6, pending_call;
    std::int16_t vector;
};

struct MillenniumAmigaViewportColorIntent {
    std::uint32_t instruction = 0, address = 0;
    std::uint16_t rgb4 = 0;
};

// Eon's shadow records the admitted COLOR00 intent without emulating a
// physical custom chip. Only the exact source-bound write is accepted.
struct MillenniumAmigaViewportColorState {
    std::optional<std::uint16_t> eon_rgb4;
    [[nodiscard]] bool apply(const MillenniumAmigaViewportColorIntent& intent) {
        const bool setup = intent.instruction == 0x41dd8 && intent.rgb4 == 0x50;
        const bool returned = intent.instruction == 0x41dec && intent.rgb4 == 0x320
            && eon_rgb4 == 0x50;
        if (intent.address != 0xdff180 || (!setup && !returned))
            return false;
        eon_rgb4 = intent.rgb4;
        return true;
    }
};

// Local instructions after OpenDevice returns. The caller must provide
// the actual return and the subsequent ExecBase read. No device result is
// synthesized here, and the next DoIO remains pending.
[[nodiscard]] inline std::optional<MillenniumAmigaViewportIoPrefix>
millennium_amiga_viewport_io_prefix(std::span<const std::uint8_t> stage,
    const MillenniumAmigaViewportReturnObservation& first_return,
    std::optional<std::uint32_t> next_exec_base) {
    const auto branch = millennium_amiga_viewport_return_prefix(stage, first_return);
    if (!branch || !branch->zero_result || !next_exec_base || *next_exec_base <= 0x1c8
        || *next_exec_base > 0xffffff || (*next_exec_base & 1U)
        || to_hex(sha256(stage.subspan(0xd9c, 0x4a))) !=
            "c76a5385ce80b9e2c53acd6a003431adc446f4b010f39918165fcbd4eb7ba169")
        return std::nullopt;
    return MillenniumAmigaViewportIoPrefix{
        {{{0x41d2c, 0x41d16, 4}, {0x41d30, 0x41e22, 4}, {0x41d27, 0x7f, 1},
          {0x41cec, 9, 2}, {0x41cf8, 0x41d1e, 4}}},
        0xdff180, 0x41dd8, 0x50, 0xdff000, 0x41cd0, *next_exec_base, 0x41de2, -0x1c8};
}

} // namespace eon
