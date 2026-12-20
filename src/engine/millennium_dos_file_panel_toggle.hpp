#pragma once

#include "engine/millennium_dos_file_panel_input.hpp"

namespace eon {

// The first $3207 record calls $74ab. This toggles the video-disable
// policy and tail-jumps to $0666 with the corresponding message index.
// The text service and its return are separate from this transition.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_file_panel_video_toggle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "File panel toggle requires its owned first-record callback";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0x76e8 || prior.next_target != 0x74ab || prior.cx != 0x74ab
        || !detail::file_panel_input_code(memory, prior.game_segment, game)
        || detail::file_panel_input_word(memory, prior.game_segment, 0x75aa) != 0x74ab
        || detail::file_panel_input_word(memory, prior.game_segment, 0x75a6) != 0x3207
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a8) != 12
        || memory.read_dos_owned_byte(prior.game_segment, 0x75ae) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a9) != 0x8d
        || memory.read_dos_owned_byte(prior.game_segment, 0xda13) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0) return result;
    for (const auto& [start, count] : {std::pair{0x3207U, 8U}, {0x74abU, 0x16U}, {0x0666U, 28U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return result;
    const auto policy = memory.read_dos_owned_byte(prior.game_segment, 0x0121);
    if (!policy) return result;
    const auto next_policy = static_cast<std::uint8_t>((*policy & 1U) ^ 1U);
    result.effects = {"millennium-file-panel-video-toggle-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x0121},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, next_policy}}};
    result.checkpoint = prior;
    result.checkpoint.ax = static_cast<std::uint16_t>(0x184U + next_policy);
    result.checkpoint.next_instruction = 0x74be;
    result.checkpoint.next_target = 0x0666;
    result.accepted = true;
    result.error.clear();
    return result;
}

// $74be tail-jumps to the text service. Its RET consumes the dispatcher
// continuation at $76e9 only after the caller has completed that index.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_file_panel_video_toggle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::uint16_t completed_text_index) {
    MillenniumDosPostGxSequenceResult result;
    result.error = "File panel toggle requires its completed owned text call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.cx != 0x74ab || prior.next_instruction != 0x74be || prior.next_target != 0x0666
        || (completed_text_index != 0x184 && completed_text_index != 0x185)
        || prior.ax != completed_text_index
        || !detail::file_panel_input_code(memory, prior.game_segment, game)
        || detail::file_panel_input_word(memory, prior.game_segment, 0x75aa) != 0x74ab
        || detail::file_panel_input_word(memory, prior.game_segment, 0x75a6) != 0x3207
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a8) != 12
        || memory.read_dos_owned_byte(prior.game_segment, 0x0121) != completed_text_index - 0x184U)
        return result;
    for (unsigned i = 0; i < 0x16U; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x74abU + i))
            != game[0x73abU + i]) return result;
    result.checkpoint = prior;
    result.checkpoint.next_instruction = 0x76e9;
    result.checkpoint.next_target = 0x0b76;
    result.checkpoint.map_navigation = true;
    result.accepted = true;
    result.error.clear();
    return result;
}

} // namespace eon
