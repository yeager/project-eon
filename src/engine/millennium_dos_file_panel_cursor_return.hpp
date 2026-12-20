#pragma once

#include "engine/millennium_dos_file_panel_input.hpp"

namespace eon {

namespace detail {
// The file panel is a callback from the $d3d5 dispatcher, not a new
// dispatcher invocation. Verify the saved caller as well as the cursor code.
[[nodiscard]] inline bool file_panel_cursor_state(const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !millennium_dos_file_panel_owned_caller(memory, sequence.game_segment, game, sequence.cx)
        || !file_panel_input_code(memory, sequence.game_segment, game)) return false;
    for (const auto& [start, count] : {std::pair{0xd3d5U, 6U}, {0x7601U, 0x19U},
             {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    const auto index = memory.read_dos_owned_byte(sequence.game_segment, 0xda1e);
    return index && *index < 12
        && file_panel_input_word(memory, sequence.game_segment, 0x75afU + 2U * *index) == 0x7610
        && file_panel_input_word(memory, sequence.game_segment, 0x75aa) == sequence.cx
        && file_panel_input_word(memory, sequence.game_segment, 0x75a6) == 0x3207
        && memory.read_dos_owned_byte(sequence.game_segment, 0x75a8) == 12
        && memory.read_dos_owned_byte(sequence.game_segment, 0x75ae) == 0;
}
[[nodiscard]] inline bool file_panel_cursor_caller(const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    return sequence.map_navigation && file_panel_cursor_state(memory, game, sequence);
}
} // namespace detail

// $0b76 waits for both low mouse bits, or both keyboard fire keys,
// to clear. The cursor is still hidden by the $76dc caller.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_file_panel_cursor_wait(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    if (prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || !detail::file_panel_cursor_caller(memory, game, prior)
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0) return std::nullopt;
    const auto keyboard = memory.read_dos_owned_byte(prior.game_segment, 0x07f9);
    if (!keyboard || *keyboard > 1) return std::nullopt;
    bool held;
    if (*keyboard) {
        const auto first = memory.read_dos_owned_byte(prior.game_segment, 0x2f36);
        const auto second = memory.read_dos_owned_byte(prior.game_segment, 0x2f23);
        if (!first || !second) return std::nullopt;
        held = *first || *second;
    } else {
        if (memory.read_dos_owned_byte(prior.game_segment, 0x07d9) != 1
            || !mouse || mouse->buttons > 3) return std::nullopt;
        held = mouse->buttons != 0;
    }
    auto next = prior;
    if (!held) { next.next_instruction = 0x76ec; next.next_target = 0x0bdf; }
    return next;
}

// The existing EGA cursor service executes $0bdf and returns at $76ef.
// $76ef then consumes the caller's $d3d8 return. This does not select a
// file or restore the previous hit list, which require a separate action.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_file_panel_cursor_return(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (prior.next_instruction != 0x76ef || prior.next_target
        || !detail::file_panel_cursor_caller(memory, game, prior)
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 1) return std::nullopt;
    auto next = prior;
    next.map_navigation = false;
    next.next_instruction = 0xd3d8;
    next.next_target = 0x7bcb;
    return next;
}

} // namespace eon
