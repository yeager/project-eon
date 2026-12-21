#pragma once

#include "engine/millennium_dos_research_presentation.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosBaseStatusText {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosF4LabelPresentation> presentation;
};

// $a1cb selects $17d through $068a. Execute its bounded control/glyph
// stream, then inspect the first record word at $a1d1. Numeric and
// subsequent text calls remain pending.
[[nodiscard]] inline MillenniumDosBaseStatusText render_millennium_dos_base_status_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosBaseStatusText out;
    out.error = "Base status text requires the owned $a1d1 EGA caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x85d4 || prior.next_instruction != 0xa1d1
        || prior.next_target != 0x068a || prior.ax != 0x17d || prior.remaining || prior.stream_call_depth
        || !driver_segment || vga.generation != prior.generation || !vga.function_zero_complete
        || vga.current_mode != 0x0e || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa1cbU, 0x21U}, {0x068aU, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto data = word(cs, 0x0116), record = word(cs, 0xda20);
    if (!data || !*data || !record || !*record || *record > 0xff56U
        || word(*data, 0x17dU * 2U) != 0x29ff || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment)
        return out;
    for (unsigned i = 0x29ff; i <= 0x2a15; ++i) if (byte(*data, i) != bank[i]) return out;
    const auto token = std::ranges::find_if(admitted, [](const AdmittedGameText& t) {
        return t.id == "millennium.dos.base-status.damage-report" && t.source_leaf == "2200AD4.BIN"
            && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_language == "en" && t.source_offset == 0x2a04 && t.source_size == 14
            && t.original_text == "DAMAGE  REPORT" && t.canonical_english == "Damage report";
    });
    const auto damage = word(cs, *record + 0xa8U);
    if (token == admitted.end() || !damage) return out;
    auto memory = initial;
    NativeRuntimeEffectBatch begin{"base-status-indexed-text-begin-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05c8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    if (!memory.apply(begin).accepted) return out;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *data; stream.helper_offset = 0x29ff;
    stream.remaining = 1; stream.special_text_phase = 1;
    std::optional<MillenniumDosResearchTextPlacement> placement;
    for (unsigned step = 0; step < 32 && stream.helper_offset < 0x2a15; ++step) {
        if (stream.helper_offset == 0x2a04) {
            const auto cursor = memory.read_dos_owned_byte(driver_segment, 0x20);
            const auto cursor_hi = memory.read_dos_owned_byte(driver_segment, 0x21);
            const auto fg_lo = memory.read_dos_owned_byte(driver_segment, 0x688);
            const auto fg_hi = memory.read_dos_owned_byte(driver_segment, 0x689);
            const auto bg_lo = memory.read_dos_owned_byte(driver_segment, 0x68a);
            const auto bg_hi = memory.read_dos_owned_byte(driver_segment, 0x68b);
            if (!cursor || !cursor_hi || !fg_lo || !fg_hi || !bg_lo || !bg_hi) return out;
            placement = capture_millennium_dos_research_text_placement(memory, driver_segment, *token,
                static_cast<std::uint16_t>(*cursor | (*cursor_hi << 8U)),
                static_cast<std::uint16_t>(*fg_lo | (*fg_hi << 8U)),
                static_cast<std::uint16_t>(*bg_lo | (*bg_hi << 8U)));
            if (!placement) { out.error = "Base status text preimage is not owned"; return out; }
        }
        const auto next = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!next.accepted || next.checkpoint.helper_offset <= stream.helper_offset
            || next.checkpoint.helper_offset > 0x2a15) { out.error = next.error; return out; }
        if (!next.effects.effects.empty()) {
            const auto applied = memory.apply(next.effects);
            if (!applied.accepted) { out.error = applied.error; return out; }
        }
        stream = next.checkpoint;
    }
    if (!placement || stream.helper_offset != 0x2a15) return out;
    NativeRuntimeEffectBatch finish{"base-status-indexed-text-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x2a16},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, *data}}};
    if (!memory.apply(finish).accepted) return out;
    const auto view = millennium_dos_research_presentation(prior.generation,
        std::span<const MillenniumDosResearchTextPlacement>(&*placement, 1));
    if (!view) return out;
    out.checkpoint = prior;
    out.checkpoint.ax = *damage ? static_cast<std::uint8_t>(*damage) : 0xbf;
    out.checkpoint.next_instruction = *damage ? 0xa1ec : 0x8606;
    out.checkpoint.next_target = *damage ? 0x06f6 : 0x068a;
    out.memory = std::move(memory); out.presentation = *view;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
