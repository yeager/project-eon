#pragma once

#include "data/deuteros_atari_boot.hpp"

#include <cstdint>
#include <optional>

namespace eon {

// Explicit caller-owned word at (A7) before the two longword pushes.
// The source bytes alone do not establish this value.
struct DeuterosAtariDisplayStackWord {
    std::uint64_t generation;
    std::uint64_t sequence;
    std::uint16_t value;
};

struct DeuterosAtariDisplayIntent {
    std::uint64_t generation;
    std::uint64_t sequence;
    std::uint16_t resolution;
    // Setscreen's two -1 addresses leave the current screen addresses alone.
    bool preserve_logical_address = true;
    bool preserve_physical_address = true;
    std::uint16_t caller_stack_cleanup_bytes = 12;
};

// Narrow Eon policy for the verified state-1 setup. This produces a display
// intent only. It does not claim that TOS ran, returned, or selected a mode.
[[nodiscard]] inline std::optional<DeuterosAtariDisplayIntent>
admit_deuteros_atari_display_intent(const DeuterosAtariState1DisplayServiceBoundary& source,
    const DeuterosAtariDisplayStackWord& stack, const std::uint64_t generation,
    const std::uint64_t previous_sequence) {
    if (!generation || stack.generation != generation || stack.sequence <= previous_sequence
        || source.branch_relative_offset != 0x48000 || source.branch_displacement != 0x09c2
        || source.branch_target_relative_offset != 0x489c6
        || source.service_setup_relative_offset != 0x489c6 || source.service_setup_byte_count != 18
        || source.branch_sha256 != "6321ea5a7fcf59fb3f07d02b6bd333a62b9c897be5a67b233a83b3c935a38bf6"
        || source.service_setup_sha256 != "a07c7766104d5bf581862d24de4e594b60414625824e8360b1677cf92e88c6f3"
        || source.first_longword_push_opcode != 0x2f3c || source.first_longword_argument != 0xffffffffU
        || source.second_longword_push_opcode != 0x2f17 || source.selector_push_opcode != 0x3f3c
        || source.xbios_selector != 5 || source.trap_opcode != 0x4e4e
        || source.stack_cleanup_opcode != 0x4fef || source.stack_cleanup_bytes != 12
        || stack.value > 2) return std::nullopt;
    return DeuterosAtariDisplayIntent{generation, stack.sequence, stack.value};
}

} // namespace eon
