#pragma once

#include "engine/millennium_dos_map_target_stack.hpp"
#include "engine/millennium_dos_target_order_cursor_return.hpp"

namespace eon {

// $b277 returns through the map's $76e5 callback frame. The callback's
// pushed zero was consumed at $b8ab before the jump to $b0c0.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
resume_millennium_dos_target_order_map(std::span<const std::uint8_t> game,
    const MillenniumDosMapTargetStack& stack, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order map resume requires its owned callback frame";
    const auto words = stack.words();
    const auto& callback = stack.checkpoint();
    const bool target = words.size() == 3 && words[2] == 0
        && callback.next_instruction == 0xb88e && callback.next_target == 0x4bf7;
    const bool home = words.size() == 2 && callback.next_instruction == 0x76e8
        && callback.next_target == 0xb145;
    if ((!target && !home) || words[0] != 0xd3d8 || words[1] != 0x76e9
        || !prior.generation || prior.generation != callback.generation
        || prior.game_segment != callback.game_segment || !prior.game_segment
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb277 || prior.next_target || prior.helper_segment
        || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || prior.target_order_cursor_destination || prior.target_order_cursor_saved_si || prior.target_order_map_resume
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xb26bU, 0x0dU}, {0x76e5U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) {
                out.error = "Target order map resume code differs at " + std::to_string(start + i);
                return out;
            }
    if (game[0xb177U] != 0xc3 || game[0x75e9U] != 0xe8 || game[0x75ecU] != 0xe8
        || static_cast<std::uint16_t>(0x76ecU + static_cast<std::uint16_t>(
            game[0x75eaU] | (static_cast<unsigned>(game[0x75ebU]) << 8U))) != 0x0b76
        || static_cast<std::uint16_t>(0x76efU + static_cast<std::uint16_t>(
            game[0x75edU] | (static_cast<unsigned>(game[0x75eeU]) << 8U))) != 0x0bdf) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x76e9;
    out.checkpoint.next_target = 0x0b76;
    out.checkpoint.target_order_map_resume = true;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $76e9 waits for release before the map's $76ec cursor-show call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_map_release(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order map release requires the owned $76e9 call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.target_order_map_resume || prior.next_instruction != 0x76e9
        || prior.next_target != 0x0b76
        || prior.helper_segment || prior.helper_offset || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto keyboard = byte(0x7f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), second = byte(0x2f23);
        if (!first || !second) return out;
        held = *first || *second;
    } else {
        if (byte(0x7d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held = mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (held) out.checkpoint.next_target = 0x0b76;
    else {
        out.checkpoint.next_instruction = 0x76ec;
        out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

// $76ef consumes the original $d3d5 map call after the cursor show returns.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_target_order_map_resume(std::span<const std::uint8_t> game,
    const MillenniumDosMapTargetStack& stack, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target order map return requires its visible cursor and owned outer frame";
    const auto words = stack.words();
    const auto& callback = stack.checkpoint();
    if (!prior.generation || prior.generation != callback.generation || prior.game_segment != callback.game_segment
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || !prior.target_order_map_resume || prior.next_instruction != 0x76ef || prior.next_target
        || !((words.size() == 3 && words[2] == 0)
            || (words.size() == 2 && callback.next_instruction == 0x76e8 && callback.next_target == 0xb145))
        || words[0] != 0xd3d8 || words[1] != 0x76e9
        || memory.read_dos_owned_byte(prior.game_segment, 0x7d8) != 1
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x76e9U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.target_order_map_resume = false;
    out.checkpoint.map_navigation = false;
    out.checkpoint.next_instruction = 0xd3d8;
    out.checkpoint.next_target = 0x7bcb;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
