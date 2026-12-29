#pragma once

#include "engine/millennium_dos_target_preview.hpp"

namespace eon {

// Relative near-call stack rooted in the executed $d3d5 CALL. No absolute
// SS:SP or historical stack bytes are asserted by this Eon-owned frame.
class MillenniumDosMapTargetStack final {
public:
    [[nodiscard]] static std::optional<MillenniumDosMapTargetStack> begin(
        std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& caller,
        const NativeRuntimeMemory& memory) {
        const auto entered = dispatch_millennium_dos_game_state(game, caller, memory);
        if (!entered.accepted || entered.checkpoint.next_instruction != 0x760f
            || entered.checkpoint.next_target != 0x7610) return std::nullopt;
        MillenniumDosMapTargetStack frame;
        frame.checkpoint_ = entered.checkpoint;
        frame.words_.push_back(0xd3d8);
        return frame;
    }

    [[nodiscard]] const MillenniumDosPostGxSequenceCheckpoint& checkpoint() const { return checkpoint_; }
    [[nodiscard]] std::span<const std::uint16_t> words() const { return words_; }
    [[nodiscard]] bool cursor_ports_required() const { return cursor_ports_required_; }

    // The command icon dispatch uses the same $76e5 call and $76e8
    // return as the target icon. It has no additional $b88d zero push.
    [[nodiscard]] bool admit_home_dispatch(const MillenniumDosPostGxSequenceCheckpoint& call,
        const NativeRuntimeMemory& memory) {
        if (words_.size() != 1 || words_[0] != 0xd3d8 || !call.eon_owned
            || call.original_execution_observed || !call.map_navigation
            || call.generation != checkpoint_.generation || call.game_segment != checkpoint_.game_segment
            || call.next_instruction != 0x76e8 || call.next_target != 0xb145 || call.cx != 0xb145
            || memory.read_dos_owned_byte(call.game_segment, 0x76e8) != 0xc3
            || memory.read_dos_owned_byte(call.game_segment, 0x75aa) != 0x45
            || memory.read_dos_owned_byte(call.game_segment, 0x75ab) != 0xb1) return false;
        words_.push_back(0x76e9);
        checkpoint_ = call;
        return true;
    }

    // The map routine balances DS/SI before $76cf. The callback's zero
    // argument remains above the original caller return at $b88e.
    [[nodiscard]] bool dispatch_target(std::span<const std::uint8_t> game,
        NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
        MillenniumDosMouseState mouse, const MillenniumDosPostGxSequenceCheckpoint* current = nullptr) {
        const auto& input = current ? *current : checkpoint_;
        if (words_.size() != 1 || words_.back() != 0xd3d8
            || input.generation != checkpoint_.generation || input.game_segment != checkpoint_.game_segment
            || !input.eon_owned || input.original_execution_observed
            || input.next_instruction != 0x760f || input.next_target != 0x7610)
            return false;
        auto scratch = memory;
        auto click = advance_millennium_dos_map_input_idle(game, input, scratch, mouse);
        if (!click.accepted || click.checkpoint.next_instruction != 0x76dc
            || click.checkpoint.next_target != 0x0bd7
            || (click.checkpoint.cx != 0xb886 && click.checkpoint.cx != 0xb88a)) {
            return false;
        }
        click.checkpoint.map_navigation = true;
        if (!click.effects.effects.empty() && !scratch.apply(click.effects).accepted) return false;
        const auto hide = draw_millennium_dos_status_cursor(game, click.checkpoint, scratch, vga);
        if (!hide.accepted || hide.checkpoint.next_instruction != 0x76e5
            || hide.checkpoint.next_target != 0xd104) return false;
        if (!hide.effects.effects.empty() && !scratch.apply(hide.effects).accepted) return false;
        const auto video = prepare_millennium_dos_status_video_request(game, hide.checkpoint, scratch);
        if (!video.accepted) return false;
        const bool interrupt = video.checkpoint.next_instruction == 0x0129
            && video.checkpoint.next_target == 0x91 && video.checkpoint.ax == 0x13;
        auto selected = video.checkpoint;
        selected.map_navigation = true;
        const bool immediate = selected.next_instruction == 0x76e8
            && selected.next_target == click.checkpoint.cx
            && validate_millennium_dos_target_callback(game, selected, scratch);
        if (!interrupt && !immediate) return false;
        if (!video.effects.effects.empty() && !scratch.apply(video.effects).accepted) return false;
        auto words = words_;
        words.push_back(0x76e9); // $76da
        words.push_back(click.checkpoint.cx); // $76db
        words.push_back(0x76df); // CALL $0bd7
        words.pop_back();       // cursor return
        auto next = video.checkpoint;
        next.map_navigation = true;
        if (immediate) {
            words.back() = static_cast<std::uint16_t>(click.checkpoint.cx == 0xb88a);
            next.ax = words.back();
            next.next_instruction = 0xb88e;
            next.next_target = 0x4bf7;
        }
        memory = std::move(scratch);
        words_ = std::move(words);
        checkpoint_ = next;
        cursor_ports_required_ = !hide.effects.effects.empty() && vga.current_mode == 0x0e;
        return true;
    }

    [[nodiscard]] std::optional<MillenniumDosPostGxSequenceCheckpoint> resume_target(
        std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& returned,
        const NativeRuntimeMemory& memory) {
        if (words_.size() != 3 || words_[0] != 0xd3d8 || words_[1] != 0x76e9
            || (words_[2] != 0xb886 && words_[2] != 0xb88a)
            || checkpoint_.next_instruction != 0x0129 || returned.next_instruction != 0x76e8
            || returned.next_target != words_[2] || returned.cx != words_[2]
            || returned.generation != checkpoint_.generation || returned.game_segment != checkpoint_.game_segment)
            return std::nullopt;
        auto dispatched = returned;
        dispatched.map_navigation = true;
        if (!validate_millennium_dos_target_callback(game, dispatched, memory)) {
            return std::nullopt;
        }
        const auto choice = static_cast<std::uint16_t>(words_[2] == 0xb88a);
        words_[2] = choice;
        dispatched.ax = choice;
        dispatched.next_instruction = 0xb88e; dispatched.next_target = 0x4bf7;
        checkpoint_ = dispatched;
        return dispatched;
    }

private:
    MillenniumDosMapTargetStack() = default;
    MillenniumDosPostGxSequenceCheckpoint checkpoint_;
    std::vector<std::uint16_t> words_;
    bool cursor_ports_required_ = false;
};

} // namespace eon
