#pragma once

#include "engine/millennium_dos_target_preview.hpp"

namespace eon {

struct MillenniumDosTargetDispatch {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t stack_pointer = 0;
};

// $d3d5 calls $7601. Its table dispatch pushes a target and RETs,
// leaving the near-call return at the top of the stack on entry to $7610.
// The caller supplies its owned live SP before the CALL.
[[nodiscard]] inline std::optional<std::uint16_t> begin_millennium_dos_map_input_stack(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    NativeRuntimeMemory& memory, std::uint16_t ss, std::uint16_t sp) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0xd3d5
        || prior.next_target != 0x7601 || !ss || sp < 4 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    const auto index = memory.read_dos_owned_byte(prior.game_segment, 0xda1e);
    if (!index || 0x75afU + 2U * *index + 1U > 0xffffU) return std::nullopt;
    const auto table = static_cast<std::uint16_t>(0x75afU + 2U * *index);
    if (memory.read_dos_owned_byte(prior.game_segment, table) != 0x10
        || memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(table + 1U)) != 0x76)
        return std::nullopt;
    // Both pushes use the caller's owned stack allocation.
    for (unsigned i = 1; i <= 4; ++i)
        if (!memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(sp - i))) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-map-input-stack-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, ss, static_cast<std::uint16_t>(sp - 2U)},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0xd3d8},
        {2, {NativeRuntimeAddressSpace::dos_segmented, ss, static_cast<std::uint16_t>(sp - 4U)},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x7610}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    return static_cast<std::uint16_t>(sp - 2U);
}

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
    auto click = advance_millennium_dos_map_input_idle(game, prior, scratch, mouse);
    out.error = "Target click does not select the owned target";
    if (!click.accepted || click.checkpoint.next_instruction != 0x76dc
        || click.checkpoint.next_target != 0x0bd7 || click.checkpoint.cx != 0xb886) return out;
    click.checkpoint.map_navigation = true;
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

// From the $7610 entry, SP points at the owned $d3d8 return created by
// $d3d5. The map-input routine balances its temporary DS/SI saves before
// $76cf. The three following pushes establish the cursor callback frame.
[[nodiscard]] inline MillenniumDosTargetDispatch dispatch_millennium_dos_target_map_frame(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosMouseState mouse, std::uint16_t ss, std::uint16_t sp) {
    MillenniumDosTargetDispatch out;
    out.error = "Target map dispatch requires the owned map caller frame";
    if (!ss || sp < 6 || prior.next_instruction != 0x760f || prior.next_target != 0x7610
        || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU}, {0x76cfU, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    if (memory.read_dos_owned_byte(ss, sp) != 0xd8
        || memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(sp + 1U)) != 0xd3) return out;
    for (unsigned i = 1; i <= 6; ++i)
        if (!memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(sp - i))) return out;
    const auto click = advance_millennium_dos_map_input_idle(game, prior, memory, mouse);
    if (!click.accepted || click.checkpoint.next_instruction != 0x76dc
        || click.checkpoint.cx != 0xb886) return out;
    auto scratch = memory;
    NativeRuntimeEffectBatch pushes{"millennium-target-map-frame-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [delta, word] : {std::pair{2U, 0x76e9U}, {4U, 0xb886U}, {6U, 0x76dfU}})
        pushes.effects.push_back({pushes.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, ss, static_cast<std::uint16_t>(sp - delta)},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(word)});
    if (!scratch.apply(pushes).accepted) return out;
    out = dispatch_millennium_dos_target_click(game, prior, scratch, vga, mouse, ss,
        static_cast<std::uint16_t>(sp - 6U));
    if (out.accepted) memory = std::move(scratch);
    return out;
}

} // namespace eon
