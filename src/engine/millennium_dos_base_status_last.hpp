#pragma once

#include "engine/millennium_dos_base_status_remaining.hpp"

namespace eon {

// Service the material selection at $a22d and the equipment heading.
// The final equipment selection is admitted only for the zero/None case.
[[nodiscard]] inline MillenniumDosBaseStatusIndexed render_millennium_dos_base_status_last(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosBaseStatusIndexed out;
    out.error = "Base status requires the owned $a22d or $a245 selection";
    const bool material = prior.next_instruction == 0xa22d && prior.next_target == 0x068a;
    const bool none = prior.next_instruction == 0xa245 && prior.next_target == 0x068a && prior.ax == 0xbf;
    if ((!material && !none) || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x85d4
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
    for (const auto& [start, count] : {std::pair{0xa22dU, 0x1bU}, {0x068aU, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto data = word(cs, 0x0116), record = word(cs, 0xda20);
    if (!data || !*data || !record || !*record || *record > 0xff52 || byte(cs, 0x05c8) != 1
        || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment) return out;
    const auto material_index = word(cs, *record + 0xacU), equipment_index = word(cs, *record + 0xaeU);
    if (!material_index || !equipment_index || *material_index > 15 || *equipment_index > 10
        || (material ? prior.ax != (*material_index ? 0xe0U + *material_index : 0xbfU)
            : *equipment_index != 0)) return out;
    auto memory = initial;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto draw = [&](std::uint16_t index, unsigned start, unsigned length, unsigned phrase) {
        if (word(*data, index * 2U) != start || (bank[index * 2U] | (static_cast<unsigned>(bank[index * 2U + 1U]) << 8U)) != start)
            return false;
        for (unsigned i = 0; i < length; ++i)
            if (byte(*data, start + i) != bank[start + i]) return false;
        const auto definitions = game_text_definitions();
        const auto def = std::ranges::find_if(definitions, [&](const GameTextDefinition& d) {
            return d.game == Game::millennium && d.platform == Platform::dos && d.source_offset == phrase
                && d.source_leaf == "2200AD4.BIN" && d.source_language == "en"
                && d.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d";
        });
        if (def == definitions.end()) return false;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == def->id && t.source_leaf == def->source_leaf && t.source_sha256 == def->source_sha256
                && t.source_language == def->source_language && t.source_offset == phrase
                && t.source_size == def->source_size && t.original_text == def->original_text
                && t.canonical_english == def->canonical_english && t.source_size <= 40
                && phrase + t.source_size <= start + length
                && std::equal(t.original_text.begin(), t.original_text.end(), bank.begin() + phrase);
        });
        if (token == admitted.end()) return false;
        auto stream = prior;
        stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
        stream.helper_segment = *data; stream.helper_offset = static_cast<std::uint16_t>(start);
        stream.remaining = 1; stream.special_text_phase = 1;
        for (unsigned n = 0; n < length; ++n) {
            const auto at = stream.helper_offset;
            if (at < start || at >= start + length) return false;
            if (at == phrase) {
                const auto current = [&](unsigned offset) -> std::optional<std::uint16_t> {
                    const auto lo = memory.read_dos_owned_byte(driver_segment, offset);
                    const auto hi = memory.read_dos_owned_byte(driver_segment, offset + 1U);
                    if (!lo || !hi) return std::nullopt;
                    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
                };
                const auto cursor = current(0x20), fg = current(0x688), bg = current(0x68a);
                if (!cursor || !fg || !bg) return false;
                auto placement = capture_millennium_dos_research_text_placement(memory, driver_segment,
                    *token, *cursor, *fg, *bg);
                if (!placement) return false;
                placements.push_back(std::move(*placement));
            }
            if (!bank[at]) {
                if (at != start + length - 1U) return false;
                NativeRuntimeEffectBatch finish{"base-status-last-return-" + std::to_string(memory.revision()), true, {
                    {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(at + 1U)},
                    {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, *data}}};
                return memory.apply(finish).accepted;
            }
            const auto next = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga.checkpoint());
            if (!next.accepted || next.checkpoint.helper_offset <= at) { out.error = next.error; return false; }
            if (!next.effects.effects.empty() && !memory.apply(next.effects).accepted) return false;
            stream = next.checkpoint;
        }
        return false;
    };
    if (material) {
        const unsigned index = prior.ax;
        if (index != 0xbf && (index < 0xe1 || index > 0xef)) return out;
        const unsigned start = bank[index * 2U] | (static_cast<unsigned>(bank[index * 2U + 1U]) << 8U);
        unsigned end = start;
        while (end < bank.size() && bank[end] >= 0x20 && end - start < 40) ++end;
        if (end >= bank.size() || bank[end] || !draw(prior.ax, start, end - start + 1U, start)
            || !draw(0x17a, 0x2994, 0x14, 0x2999)) return out;
    } else if (!draw(0xbf, 0x0c1c, 5, 0x0c1c)) return out;
    const auto view = millennium_dos_research_presentation(prior.generation, placements);
    if (!view || placements.size() != (material ? 2U : 1U)) return out;
    out.checkpoint = prior;
    out.checkpoint.ax = material ? (*equipment_index ? static_cast<std::uint16_t>(0x51U + *equipment_index) : 0xbf) : 0xbf;
    out.checkpoint.next_instruction = material ? 0xa245 : 0x863c;
    out.checkpoint.next_target = material ? 0x068a : 0;
    out.memory = std::move(memory); out.vga = std::move(vga); out.presentation = *view;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
