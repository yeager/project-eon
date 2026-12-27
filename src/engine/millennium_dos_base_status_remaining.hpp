#pragma once

#include "engine/millennium_dos_base_status_followup.hpp"
#include "engine/millennium_dos_energy_calculation.hpp"

namespace eon {

// $a215 follows the decimal service, then $179 is printed. The other
// branch enters $863c by a tail jump. Its return address belongs to the
// caller of the containing routine and is deliberately left unresolved.
[[nodiscard]] inline MillenniumDosBaseStatusIndexed render_millennium_dos_base_status_remaining(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosBaseStatusIndexed out;
    out.error = "Base status requires the owned $a215 or $863c continuation";
    const bool number = prior.next_instruction == 0xa215 && prior.next_target == 0x06f6;
    const bool energy = prior.next_instruction == 0x863c && !prior.next_target && (prior.ax == 0x4d || prior.ax == 0xbf);
    if ((!number && !energy) || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x85d4
        || prior.remaining || prior.stream_call_depth || !driver_segment
        || initial_vga.checkpoint().generation != prior.generation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (unsigned i = 0; i < 0x37; ++i)
        if (byte(cs, 0xa211U + i) != game[0xa111U + i]) return out;
    const auto record = word(cs, 0xda20);
    if (!record || !*record || *record > 0xff52) return out;
    const auto following = word(cs, *record + 0xaaU);
    if (!following || (number ? (!*following || *following != prior.ax || *following > 999) : *following != 0))
        return out;
    auto memory = initial;
    auto vga = initial_vga;
    if (energy) {
        const auto calculation = plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c);
        if (!calculation.accepted || calculation.writes.empty()) { out.error = calculation.error; return out; }
        NativeRuntimeEffectBatch effects{"base-status-energy-return-" + std::to_string(memory.revision()), true, {}};
        for (const auto& w : calculation.writes)
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, w.offset},
                w.word ? MemoryTransferElementWidth::word : MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, w.value});
        if (!memory.apply(effects).accepted) return out;
        out.checkpoint = prior; out.checkpoint.ax = calculation.writes.back().value;
        out.checkpoint.next_instruction = 0x86b3; out.checkpoint.next_target = 0;
        out.memory = std::move(memory); out.vga = std::move(vga);
        out.presentation = MillenniumDosF4LabelPresentation{prior.generation, {}};
        out.accepted = true; out.error.clear(); return out;
    }
    if (!driver_segment || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || byte(cs, 0x05c8) != 1 || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment)
        return out;
    for (const auto& [start, count] : {std::pair{0x06f6U, 0x46U}, {0x077eU, 0x3fU}, {0x068aU, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto flag = byte(cs, 0x06db);
    if (!flag || *flag > 2) return out;
    const auto store_flag = [&](std::uint8_t value) {
        NativeRuntimeEffectBatch effects{"base-status-followup-flag-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value}}};
        return memory.apply(effects).accepted;
    };
    const auto glyph = [&](std::uint8_t ch) {
        const auto draw = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(),
            cs, driver_segment, ch);
        if (!draw.accepted) { out.error = draw.error; return false; }
        const auto ports = vga.execute_ega_f4_selected_text_ports(driver, draw.ports, prior.generation);
        if (!ports.accepted) { out.error = ports.error; return false; }
        return memory.apply(draw.effects).accepted;
    };
    unsigned leading = *flag;
    const unsigned value = *following;
    for (const unsigned digit : {value / 100U, (value / 10U) % 10U}) {
        if (digit) {
            if (!store_flag(1) || !glyph(static_cast<std::uint8_t>('0' + digit))) return out;
            leading = 1;
        } else if (leading != 2 && !glyph(leading ? '0' : ' ')) return out;
    }
    if (!store_flag(0) || !glyph(static_cast<std::uint8_t>('0' + value % 10U))) return out;
    const auto data = word(cs, 0x0116);
    if (!data || !*data || word(*data, 0x179U * 2U) != 0x2980) return out;
    for (unsigned i = 0; i < 0x14; ++i)
        if (byte(*data, 0x2980U + i) != bank[0x2980U + i]) return out;
    const auto definitions = game_text_definitions();
    const auto def = std::ranges::find_if(definitions, [](const GameTextDefinition& d) {
        return d.id == "millennium.dos.base-status.followup.materials" && d.source_leaf == "2200AD4.BIN"
            && d.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && d.source_offset == 0x2985 && d.source_size == 9;
    });
    if (def == definitions.end()) { out.error = "Materials text has no definition"; return out; }
    const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
        return t.id == def->id && t.source_leaf == def->source_leaf && t.source_sha256 == def->source_sha256
            && t.source_language == def->source_language && t.source_offset == def->source_offset
            && t.source_size == def->source_size && t.original_text == def->original_text
            && t.canonical_english == def->canonical_english
            && std::equal(t.original_text.begin(), t.original_text.end(), bank.begin() + 0x2985);
    });
    if (token == admitted.end()) { out.error = "Materials text lacks localization"; return out; }
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *data; stream.helper_offset = 0x2980;
    stream.remaining = 1; stream.special_text_phase = 1;
    std::optional<MillenniumDosResearchTextPlacement> placement;
    for (unsigned n = 0; n < 0x14; ++n) {
        const auto at = stream.helper_offset;
        if (at < 0x2980 || at >= 0x2994) return out;
        if (at == 0x2985) {
            const auto cursor = memory.read_dos_owned_byte(driver_segment, 0x20);
            const auto cursor_hi = memory.read_dos_owned_byte(driver_segment, 0x21);
            const auto fg = memory.read_dos_owned_byte(driver_segment, 0x688);
            const auto fg_hi = memory.read_dos_owned_byte(driver_segment, 0x689);
            const auto bg = memory.read_dos_owned_byte(driver_segment, 0x68a);
            const auto bg_hi = memory.read_dos_owned_byte(driver_segment, 0x68b);
            if (!cursor || !cursor_hi || !fg || !fg_hi || !bg || !bg_hi) return out;
            placement = capture_millennium_dos_research_text_placement(memory, driver_segment, *token,
                static_cast<std::uint16_t>(*cursor | (*cursor_hi << 8U)),
                static_cast<std::uint16_t>(*fg | (*fg_hi << 8U)), static_cast<std::uint16_t>(*bg | (*bg_hi << 8U)));
            if (!placement) return out;
        }
        if (at == 0x2993) {
            if (!placement) return out;
            NativeRuntimeEffectBatch finish{"base-status-materials-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0x2994},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, *data}}};
            if (!memory.apply(finish).accepted) return out;
            const auto next_index = word(cs, *record + 0xacU);
            const auto view = millennium_dos_research_presentation(prior.generation,
                std::span<const MillenniumDosResearchTextPlacement>(&*placement, 1));
            if (!next_index || !view) return out;
            out.checkpoint = prior;
            out.checkpoint.ax = *next_index ? static_cast<std::uint16_t>(0xe0U + *next_index) : 0xbf;
            out.checkpoint.next_instruction = 0xa22d; out.checkpoint.next_target = 0x068a;
            out.memory = std::move(memory); out.vga = std::move(vga); out.presentation = *view;
            out.accepted = true; out.error.clear(); return out;
        }
        const auto next = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga.checkpoint());
        if (!next.accepted || next.checkpoint.helper_offset <= at) { out.error = next.error; return out; }
        if (!next.effects.effects.empty() && !memory.apply(next.effects).accepted) return out;
        stream = next.checkpoint;
    }
    return out;
}

} // namespace eon
