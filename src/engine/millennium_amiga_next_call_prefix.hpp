#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// Register order matches the ascending memory layout of MOVEM.L:
// D0-D3, D7, A0-A6. A7 points to the caller's JSR return word pair.
struct MillenniumAmigaNextCallObservation {
    std::uint32_t entry = 0, stack_pointer = 0, caller_return = 0;
    std::array<std::uint32_t, 12> registers{};
};

struct MillenniumAmigaNextCallPrefix {
    std::uint32_t saved_registers_address = 0, callee_stack_pointer = 0;
    std::uint32_t call_return = 0, pending_target = 0;
    std::array<std::uint32_t, 12> saved_registers{};
};

// Describe only MOVEM.L and BSR. The callee and its return remain pending.
// The runtime must own the caller frame and apply the stack writes atomically.
[[nodiscard]] inline std::optional<MillenniumAmigaNextCallPrefix>
millennium_amiga_next_call_prefix(std::span<const std::uint8_t> stage,
    const MillenniumAmigaNextCallObservation& observation) {
    if (observation.entry != 0x49408 || observation.caller_return != 0x4255e
        || observation.stack_pointer < 52 || observation.stack_pointer > 0xfffffc
        || (observation.stack_pointer & 1U) || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x1558, 6))) !=
            "45d03ff9d02a5c49a76a030f2c9772a98545856f4033650448f5bb4b21e2500c"
        || to_hex(sha256(stage.subspan(0x8408, 14))) !=
            "c4233d5d52c1d083820599ab6124e2caab1a4b1190ec055dfdc1ca164a7e9ee1")
        return std::nullopt;
    return MillenniumAmigaNextCallPrefix{observation.stack_pointer - 48,
        observation.stack_pointer - 52, 0x49410, 0x4944a, observation.registers};
}

} // namespace eon
