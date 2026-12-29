#pragma once

#include "engine/millennium_dos_target_order_status.hpp"

namespace eon {

struct MillenniumDosTargetOrderTransitResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosF4LabelPresentation::SelectedText> label;
};

// $aede pops DX saved at $aeb5, clears AH, adds $110 and calls $0666.
// State three has DL=$03, selecting the transit bank stream.
[[nodiscard]] inline MillenniumDosTargetOrderTransitResult
render_millennium_dos_target_order_transit(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosTargetOrderTransitResult out;
    out.error = "Target order transit requires the owned state-three status return";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaede || caller.next_target
        || caller.ax != 0x6a || caller.helper_segment || caller.helper_offset || caller.remaining
        || caller.stream_call_depth || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = caller.game_segment;
    for (const auto& [start, count] : {std::pair{0xaea1U, 0x0bU}, {0xaeb4U, 3U},
            {0xaedeU, 9U}, {0x0666U, 0x1cU}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment
        || word(cs, 0xda2a) != caller.si || caller.si < 4 || (caller.si - 4U) % 0x50U
        || (caller.si - 4U) / 0x50U >= 32
        || (byte(*pool, caller.si) != 1 && byte(*pool, caller.si) != 6)
        || word(*pool, caller.si + 0x1aU) != 3 || word(cs, 0x05ca) != 0x77e
        || word(cs, 0x05cc) != *bank_segment || byte(cs, 0x05c8) != 0
        || word(*bank_segment, 0x226) != 0x12d6) return out;
    for (unsigned i = 0; i < 15; ++i)
        if (byte(*bank_segment, 0x12d6 + i) != bank[0x12d6 + i]) return out;
    const auto token = std::ranges::find_if(admitted, [&](const auto& t) {
        return t.id == "millennium.dos.target-order.transit" && t.source_language == "en"
            && t.source_leaf == "2200AD4.BIN" && t.source_sha256
                == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_offset == 0x12d6 && t.source_size == 14 && t.original_text == "In transit to ";
    });
    if (token == admitted.end()) return out;
    const auto defs = game_text_definitions();
    const auto def = std::ranges::find_if(defs, [&](const auto& d) {
        return d.game == Game::millennium && d.platform == Platform::dos && d.id == token->id
            && d.source_leaf == token->source_leaf && d.source_sha256 == token->source_sha256
            && d.source_offset == token->source_offset && d.source_size == token->source_size
            && d.original_text == token->original_text && d.canonical_english == token->canonical_english;
    });
    if (def == defs.end()) return out;
    if (vga.current_mode == 0x13) {
        out.label = capture_millennium_dos_home_order_mcga_text(initial, vga, caller.generation,
            cs, driver_segment, *token);
    } else if (vga.current_mode == 0x0e && vga.generation == caller.generation) {
        const auto pos = word(driver_segment, 0x20), fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
        if (!pos || !fg || !bg) return out;
        const auto placement = capture_millennium_dos_research_text_placement(initial, driver_segment, *token, *pos, *fg, *bg);
        if (!placement) return out;
        out.label = MillenniumDosF4LabelPresentation::SelectedText{*token,
            static_cast<std::uint16_t>((*pos % 80U) * 8U), static_cast<std::uint16_t>(*pos / 80U),
            224, 8, 224, placement->foreground_index, placement->background_index, true, true,
            placement->background_pixels};
    }
    if (!out.label) return out;
    auto memory = initial;
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7; stream.ax = 0x113;
    stream.helper_segment = *bank_segment; stream.helper_offset = 0x12d6; stream.remaining = 1;
    for (unsigned budget = 0; budget < 16; ++budget) {
        const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
        if (!op) return out;
        if (!*op) {
            if (stream.helper_segment != *bank_segment || stream.helper_offset != 0x12e4) return out;
            NativeRuntimeEffectBatch effects{"target-order-transit-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0x12e5},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, *bank_segment}}};
            if (!memory.apply(effects).accepted) return out;
            out.checkpoint = caller; out.checkpoint.next_instruction = 0xaee7; out.checkpoint.ax = 0x113;
            out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.next_instruction != 0x067b || step.checkpoint.next_target != 0x05f7
            || step.checkpoint.helper_segment != *bank_segment || step.checkpoint.helper_offset != stream.helper_offset + 1U) {
            out.error = step.error; return out;
        }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    return out;
}

} // namespace eon
