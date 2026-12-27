#pragma once

#include "engine/millennium_dos_base_status_indexed.hpp"

namespace eon {

// $a211 services index $178 before the numeric call. $a245 returns
// from index $4d and jumps to $863c. Preserve both distinct returns.
[[nodiscard]] inline MillenniumDosBaseStatusIndexed render_millennium_dos_base_status_followup(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosBaseStatusIndexed out;
    out.error = "Base status followup requires the owned $a211 or $a245 caller";
    const bool casualties = prior.next_instruction == 0xa211 && prior.ax == 0x178;
    const bool attack = prior.next_instruction == 0xa245 && prior.ax == 0x4d;
    if ((!casualties && !attack) || prior.next_target != 0x068a || !prior.generation || !prior.game_segment
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x85d4
        || prior.remaining || prior.stream_call_depth || !driver_segment
        || initial_vga.checkpoint().generation != prior.generation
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
    for (const auto& [start, count] : {std::pair{0xa1d1U, 0x77U}, {0x068aU, 0x1cU}, {0x863cU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto data = word(cs, 0x0116), record = word(cs, 0xda20);
    if (!data || !*data || !record || !*record || *record > 0xff52 || byte(cs, 0x05c8) != 1
        || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment) return out;
    const auto following = word(cs, *record + 0xaaU);
    if (!following || (casualties ? !*following : *following != 0)) return out;
    const unsigned start = casualties ? 0x296bU : 0x0623U;
    const unsigned length = casualties ? 0x15U : 0x17U;
    const unsigned table = prior.ax * 2U;
    if (word(*data, table) != start || (bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U)) != start)
        return out;
    for (unsigned i = 0; i < length; ++i)
        if (byte(*data, start + i) != bank[start + i]) return out;
    auto memory = initial;
    auto vga = initial_vga;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *data; stream.helper_offset = static_cast<std::uint16_t>(start);
    stream.remaining = 1; stream.special_text_phase = 1;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    for (unsigned n = 0; n < length; ++n) {
        const auto at = stream.helper_offset;
        if (at < start || at >= start + length) return out;
        if (!bank[at]) {
            if (at != start + length - 1U || placements.size() != (casualties ? 1U : 2U)) return out;
            NativeRuntimeEffectBatch finish{"base-status-followup-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(at + 1U)},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, *data}}};
            if (!memory.apply(finish).accepted) return out;
            const auto view = millennium_dos_research_presentation(prior.generation, placements);
            if (!view) return out;
            out.checkpoint = prior;
            out.checkpoint.ax = casualties ? *following : 0x4d;
            out.checkpoint.next_instruction = casualties ? 0xa215 : 0x863c;
            out.checkpoint.next_target = casualties ? 0x06f6 : 0;
            out.memory = std::move(memory); out.vga = std::move(vga); out.presentation = *view;
            out.accepted = true; out.error.clear(); return out;
        }
        const bool phrase = at == (casualties ? 0x2970U : 0x0628U) || (!casualties && at == 0x0631U);
        if (phrase) {
            const auto definitions = game_text_definitions();
            const auto def = std::ranges::find_if(definitions, [&](const GameTextDefinition& d) {
                return d.game == Game::millennium && d.platform == Platform::dos && d.source_offset == at
                    && d.source_leaf == "2200AD4.BIN" && d.source_language == "en"
                    && d.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d";
            });
            if (def == definitions.end()) { out.error = "Base status followup has no text definition"; return out; }
            const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
                return t.id == def->id && t.source_offset == at && t.source_language == def->source_language
                    && t.source_leaf == def->source_leaf && t.source_sha256 == def->source_sha256
                    && t.source_size == def->source_size && t.original_text == def->original_text
                    && t.canonical_english == def->canonical_english && t.source_size <= 40
                    && at + t.source_size <= bank.size()
                    && std::equal(t.original_text.begin(), t.original_text.end(), bank.begin() + at);
            });
            if (token == admitted.end()) { out.error = "Base status followup lacks localization"; return out; }
            const auto cursor = word(driver_segment, 0x20), fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
            if (!cursor || !fg || !bg) return out;
            auto placement = capture_millennium_dos_research_text_placement(memory, driver_segment,
                *token, *cursor, *fg, *bg);
            if (!placement) return out;
            placements.push_back(std::move(*placement));
        }
        const auto next = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga.checkpoint());
        if (!next.accepted || next.checkpoint.helper_offset <= at) { out.error = next.error; return out; }
        if (!next.effects.effects.empty() && !memory.apply(next.effects).accepted) return out;
        stream = next.checkpoint;
    }
    return out;
}

} // namespace eon
