#pragma once

#include "engine/millennium_dos_planet_info_return.hpp"
#include "engine/millennium_dos_analysis_short.hpp"

namespace eon {

struct MillenniumDosPlanetTextStep {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
};

// Execute the $d0 stream one control or glyph at a time. The bank's
// foreground/background and five position commands are checked by the plan.
[[nodiscard]] inline MillenniumDosPlanetTextStep advance_millennium_dos_planet_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t eg6,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPlanetTextStep out;
    auto& r = out.sequence;
    r.error = "Planet text requires the owned $8477 stream and EG6 state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || !eg6) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto data = word(prior.game_segment, 0x0116);
    if (!data || !*data) return out;
    const auto plan = plan_millennium_dos_planet_info_text(game, bank, memory,
        prior.game_segment, *data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted) { r.error = plan.error; return out; }
    auto next = prior;
    r.effects = {"millennium-planet-text-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto append = [&](const NativeRuntimeEffectBatch& effects) {
        for (auto effect : effects.effects) {
            effect.order = r.effects.effects.size() + 1U; r.effects.effects.push_back(effect);
        }
    };
    const unsigned phase = prior.planet_text_phase, label = prior.planet_label, glyph = prior.planet_glyph;
    if (!phase) {
        if (prior.next_instruction != 0x8477 || prior.next_target != 0x068a || prior.ax != 0xd0
            || label || glyph) return out;
        put(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.helper_segment = *data; next.helper_offset = 0x0d4e; next.planet_text_phase = 1;
    } else {
        if (prior.next_instruction != 0x069f || prior.next_target != 0x05f7
            || prior.helper_segment != *data || byte(prior.game_segment, 0x05c8) != 1) return out;
        if (phase == 1 || phase == 2) {
            if (label || glyph || prior.helper_offset != (phase == 1 ? 0x0d4e : 0x0d50)) return out;
            const auto color = set_millennium_dos_analysis_color(game, driver, memory,
                prior.game_segment, eg6, phase == 2, phase == 1 ? 14 : 0);
            if (!color.accepted) { r.error = color.error; return out; }
            append(color.effects);
            next.helper_offset += 2; ++next.planet_text_phase;
        } else if (phase == 3) {
            if (label >= plan.labels.size() || glyph || prior.helper_offset != plan.labels[label].offset - 3U) return out;
            const auto pos = position_millennium_dos_planet_info(game, driver, memory,
                prior.game_segment, eg6, plan.labels[label].position);
            if (!pos.accepted) { r.error = pos.error; return out; }
            append(pos.effects); next.helper_offset += 3; next.planet_text_phase = 4;
        } else if (phase == 4) {
            if (label >= plan.labels.size() || glyph >= 11
                || prior.helper_offset != plan.labels[label].offset + glyph) return out;
            const auto draw = draw_millennium_dos_planet_info_glyph(game, bank, driver, memory, vga,
                prior.game_segment, *data, eg6, label, glyph);
            if (!draw.accepted) { r.error = draw.error; return out; }
            append(draw.effects); out.ports = draw.ports;
            if (!glyph) next.planet_background[label] = draw.background_pixels;
            ++next.planet_drawn[label]; ++next.helper_offset;
            if (glyph == 10) {
                next.planet_glyph = 0; ++next.planet_label;
                if (label == 4) {
                    if (byte(*data, next.helper_offset) != 0) return out;
                    ++next.helper_offset;
                    put(0x05ca, MemoryTransferElementWidth::word, next.helper_offset);
                    put(0x05cc, MemoryTransferElementWidth::word, *data);
                    next.planet_text_phase = 5; next.next_instruction = 0x847a; next.next_target = 0;
                    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
                }
                next.planet_text_phase = 3;
            } else ++next.planet_glyph;
        } else return out;
    }
    next.next_instruction = 0x069f; next.next_target = 0x05f7;
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

// $8485 starts the separate numeric positioning stream.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_planet_text(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Planet text return requires five completed labels";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.planet_text_phase != 5
        || prior.planet_label != 5 || prior.planet_glyph || prior.next_instruction != 0x847a
        || prior.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto n : prior.planet_drawn) if (n != 11) return out;
    for (unsigned i = 0; i < 15; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x847aU + i))
            != game[0x837aU + i]) return out;
    if (memory.read_dos_owned_byte(prior.game_segment, 0x7c12) != 0x16
        || memory.read_dos_owned_byte(prior.game_segment, 0x7c15) != 0x10
        || memory.read_dos_owned_byte(prior.game_segment, 0x7c17) != 0) return out;
    out.effects = {"millennium-planet-numeric-start-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x7c13},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x140c},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x7c16},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 4}}};
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x8489; out.checkpoint.next_target = 0x05f1;
    out.checkpoint.helper_segment = prior.game_segment; out.checkpoint.helper_offset = 0x7c12;
    out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosPlanetLifeText {
    std::uint16_t offset, size;
    std::string_view key;
};

// $70..$76 are plain bank strings with one trailing layout space.
// $70 is the original planet Human string; $71 is a distinct source range.
inline constexpr std::array millennium_dos_planet_life_text{
    MillenniumDosPlanetLifeText{0x817, 6, "millennium.dos.planet.life-human-70"},
    MillenniumDosPlanetLifeText{0x81e, 6, "millennium.dos.research.life-human"},
    MillenniumDosPlanetLifeText{0x825, 10, "millennium.dos.research.life-hydrogoid"},
    MillenniumDosPlanetLifeText{0x830, 8, "millennium.dos.research.life-martian"},
    MillenniumDosPlanetLifeText{0x839, 8, "millennium.dos.research.life-nitroid"},
    MillenniumDosPlanetLifeText{0x842, 10, "millennium.dos.research.life-methanoid"},
    MillenniumDosPlanetLifeText{0x84d, 11, "millennium.dos.research.life-sulphuroid"},
};

[[nodiscard]] inline std::optional<MillenniumDosF4LabelPresentation> millennium_dos_planet_text_presentation(
    const MillenniumDosPostGxSequenceCheckpoint& sequence, std::span<const AdmittedGameText> admitted) {
    if (!sequence.generation || !sequence.eon_owned || sequence.original_execution_observed
        || !sequence.map_navigation || !sequence.map_planet_panel || !sequence.planet_text_phase
        || sequence.planet_text_phase > 5 || sequence.planet_label > 5) return std::nullopt;
    MillenniumDosF4LabelPresentation view;
    view.generation = sequence.generation;
    for (unsigned i = 0; i < millennium_dos_planet_info_labels.size(); ++i) {
        const auto drawn = sequence.planet_drawn[i];
        if (!drawn) continue;
        const auto& label = millennium_dos_planet_info_labels[i];
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.id == label.key && text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == label.offset && text.source_size == 11 && text.original_text.size() == 11;
        });
        if (drawn > 11 || token == admitted.end() || sequence.planet_background[i].size() != 176U * 8U)
            return std::nullopt;
        view.selected_text.push_back({*token, 0, static_cast<std::uint16_t>((label.position >> 8U) * 8U),
            176, 8, static_cast<std::uint16_t>(drawn * 16U), 14, 0, drawn == 11, true,
            sequence.planet_background[i]});
    }
    for (unsigned i = 0; i < 2; ++i) {
        if (i == 0 && sequence.planet_indexed_background[0].size() == 1152) {
            const unsigned total = sequence.planet_indexed_drawn[0];
            if (total > 18) return std::nullopt;
            for (unsigned line = 0; line < 2; ++line) {
                const unsigned drawn = line ? (total > 9 ? total - 9 : 0) : std::min(total, 9U);
                if (!drawn) continue;
                const auto key = line ? "millennium.dos.planet.lockout" : "millennium.dos.planet.failsafe";
                const unsigned offset = line ? 0xf81U : 0xf75U;
                const auto& background = line ? sequence.planet_indexed_second_background : sequence.planet_indexed_background[0];
                const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
                    return text.id == key && text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                        && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                        && text.source_offset == offset && text.source_size == 9 && text.original_text.size() == 9;
                });
                if (token == admitted.end() || background.size() != 1152) return std::nullopt;
                view.selected_text.push_back({*token, 480, static_cast<std::uint16_t>(72U + line * 8U),
                    144, 8, static_cast<std::uint16_t>(drawn * 16U), 15, 0, drawn == 9, true, background});
            }
            continue;
        }
        const auto drawn = sequence.planet_indexed_drawn[i];
        if (!drawn) continue;
        if (i == 1 && (sequence.planet_life_index < 0x70 || sequence.planet_life_index > 0x76))
            return std::nullopt;
        const auto life = millennium_dos_planet_life_text[
            i == 0 ? 0U : static_cast<unsigned>(sequence.planet_life_index - 0x70U)];
        const unsigned size = i == 0 ? 4U : life.size;
        const auto key = i == 0 ? std::string_view{"millennium.dos.planet.material-iron"} : life.key;
        const unsigned offset = i == 0 ? 0xf3fU : life.offset;
        const unsigned text_size = i == 0 || sequence.planet_life_index == 0x70 ? size : size - 1U;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& text) {
            return text.id == key && text.source_language == "en" && text.source_leaf == "2200AD4.BIN"
                && text.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && text.source_offset == offset && text.source_size == text_size
                && text.original_text.size() == text_size;
        });
        if (drawn > size || token == admitted.end() || sequence.planet_indexed_background[i].size() != size * 16U * 8U)
            return std::nullopt;
        // The bank's trailing space advances the cursor without belonging to
        // the translated word. Preserve its native pixels outside the overlay.
        std::vector<std::uint8_t> background;
        const unsigned width = text_size * 16U, stride = size * 16U;
        for (unsigned row = 0; row < 8; ++row) {
            const auto first = sequence.planet_indexed_background[i].begin() + row * stride;
            background.insert(background.end(), first, first + width);
        }
        view.selected_text.push_back({*token, 192, static_cast<std::uint16_t>(168U + i * 8U),
            static_cast<std::uint16_t>(width), 8,
            static_cast<std::uint16_t>(std::min<unsigned>(drawn, text_size) * 16U),
            4, 0, drawn >= text_size, true, std::move(background)});
    }
    return view;
}

} // namespace eon
