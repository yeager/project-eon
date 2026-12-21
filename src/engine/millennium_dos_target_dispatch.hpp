#pragma once

#include "engine/millennium_dos_target_preview.hpp"

namespace eon {

struct MillenniumDosTargetDispatch {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t stack_pointer = 0;
};

// Commit a real map click through the cursor and video services. At $76dc
// the caller owns the stack words $76df, $b886 and $76e9, in that order.
// The returned SP points to the zero pushed by $b88d, before CALL $4bf7.
// A disabled video service requires an INT 10h return and remains outside
// this bounded transaction.
[[nodiscard]] inline MillenniumDosTargetDispatch dispatch_millennium_dos_target_click(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosMouseState mouse, std::uint16_t ss, std::uint16_t sp) {
    MillenniumDosTargetDispatch out;
    out.error = "Target dispatch requires the owned click, video and caller stack";
    if (!ss || sp > 0xfff9 || !mouse.buttons) return out;
    const auto stack_word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(ss, at);
        const auto hi = memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (stack_word(sp) != 0x76df || stack_word(sp + 2U) != 0xb886
        || stack_word(sp + 4U) != 0x76e9) return out;
    auto scratch = memory;
    const auto click = advance_millennium_dos_map_input_idle(game, prior, scratch, mouse);
    out.error = "Target click does not select the owned target";
    if (!click.accepted || click.checkpoint.next_instruction != 0x76dc
        || click.checkpoint.next_target != 0x0bd7 || click.checkpoint.cx != 0xb886) return out;
    if (!click.effects.effects.empty() && !scratch.apply(click.effects).accepted) return out;
    out.error = "Target cursor hide was not accepted";
    const auto hide = draw_millennium_dos_status_cursor(game, click.checkpoint, scratch, vga);
    if (!hide.accepted || hide.checkpoint.next_instruction != 0x76e5
        || hide.checkpoint.next_target != 0xd104) return out;
    if (!hide.effects.effects.empty() && !scratch.apply(hide.effects).accepted) return out;
    out.error = "Target video request was not accepted";
    const auto video = prepare_millennium_dos_status_video_request(game, hide.checkpoint, scratch);
    if (!video.accepted || video.checkpoint.next_instruction != 0x76e8
        || video.checkpoint.next_target != 0xb886) return out;
    if (!video.effects.effects.empty() && !scratch.apply(video.effects).accepted) return out;
    out.error = "Target callback was not accepted";
    const auto callback = enter_millennium_dos_target_callback(
        game, video.checkpoint, scratch, ss, static_cast<std::uint16_t>(sp + 4U));
    if (!callback.accepted || !scratch.apply(callback.effects).accepted) return out;
    out.checkpoint = callback.checkpoint;
    out.stack_pointer = static_cast<std::uint16_t>(sp + 2U);
    memory = std::move(scratch);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
