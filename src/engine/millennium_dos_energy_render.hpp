#pragma once

#include "engine/millennium_dos_energy_calculation.hpp"
#include "engine/millennium_dos_energy_text_plan.hpp"
#include "engine/millennium_dos_f4_selected_text.hpp"
#include "engine/millennium_dos_energy_number_draw.hpp"
#include "engine/millennium_dos_analysis_short.hpp"

namespace eon {

struct MillenniumDosEnergyStep {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
};

// $8382..$842b. Each call commits one source operation or one glyph. The
// scratch stream at $7c12 and the decimal flag at $6db remain owned state.
[[nodiscard]] inline MillenniumDosEnergyStep advance_millennium_dos_energy_numbers(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosEnergyStep out;
    auto& r = out.sequence;
    r.error = "Energy decimal continuation requires owned source and state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_energy_panel || prior.energy_phase != 9) return out;
    const auto plan = plan_millennium_dos_energy_numbers(game, memory, prior.game_segment, 0x8382, 0);
    if (!plan.accepted || plan.text_index != 0x5c) { r.error = plan.error; return out; }
    if (prior.energy_number_stage && (prior.energy_number_values[0] != plan.saved_first
        || prior.energy_number_values[1] != plan.saved_second)) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    auto next = prior;
    r.effects = {"millennium-energy-decimal-" + std::to_string(memory.revision()), true, {}};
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
    const auto position = [&](std::uint16_t pos, bool transparent) {
        const auto p = position_millennium_dos_energy_number(game, driver, memory,
            prior.game_segment, driver_segment, pos);
        if (!p.accepted) { r.error = p.error; return false; }
        const auto color = set_millennium_dos_analysis_color(game, driver, memory,
            prior.game_segment, driver_segment, false, 14);
        if (!color.accepted) { r.error = color.error; return false; }
        append(p.effects); append(color.effects);
        put(0x05c8, MemoryTransferElementWidth::byte, transparent ? 1 : 0);
        put(0x05ca, MemoryTransferElementWidth::word, 0x7c18);
        put(0x05cc, MemoryTransferElementWidth::word, prior.game_segment);
        return true;
    };
    const auto scratch = [&](std::uint16_t pos, bool set_color) {
        put(0x7c13, MemoryTransferElementWidth::word, pos);
        if (set_color) put(0x7c16, MemoryTransferElementWidth::byte, 14);
    };
    const auto glyph = [&](std::uint8_t ch, bool transparent) {
        const auto draw = draw_millennium_dos_energy_number(game, driver, memory, vga,
            prior.game_segment, driver_segment, ch, transparent);
        if (!draw.accepted) { r.error = draw.error; return false; }
        append(draw.effects); out.ports = draw.ports; return true;
    };
    const auto decimal = [&](std::uint16_t value, bool full_word) {
        const auto digits = format_millennium_dos_energy_decimal(value, prior.energy_number_format, full_word);
        if (!digits.count || prior.energy_number_glyph >= digits.count) return false;
        const auto ch = digits.glyphs[prior.energy_number_glyph];
        const bool last = prior.energy_number_glyph + 1U == digits.count;
        if (!glyph(ch, full_word)) return false;
        if (last || (ch >= '1' && ch <= '9'))
            put(0x06db, MemoryTransferElementWidth::byte, last ? 0 : 1);
        if (!last) ++next.energy_number_glyph;
        return last;
    };
    constexpr std::array<std::uint16_t, 5> positions{0x0700, 0x0907, 0x090c, 0x0b07, 0x0b0c};
    constexpr std::array<std::uint16_t, 5> calls{0x83c2, 0x83f0, 0x8400, 0x8412, 0x8422};
    switch (prior.energy_number_stage) {
    case 0:
        if (prior.next_instruction != 0x8382 || prior.next_target) return out;
        scratch(0x0e07, true);
        next.energy_number_values = {plan.saved_first, plan.saved_second};
        next.energy_number_stage = 1; next.next_instruction = 0x839d; next.next_target = 0x05e9;
        break;
    case 1: {
        const unsigned row = prior.energy_number_row;
        if (row >= 10 || prior.next_instruction != 0x839d || prior.next_target != 0x05e9
            || word(0x7c13) != plan.rows[row].position || byte(0x7c16) != 14) return out;
        const auto format = byte(0x06db);
        if (!format || *format > 2 || !position(plan.rows[row].position, false)) return out;
        next.energy_number_format = *format; next.energy_number_glyph = 0;
        next.energy_number_stage = 2; next.next_instruction = 0x83a5; next.next_target = 0x06f6;
        break;
    }
    case 2: {
        const unsigned row = prior.energy_number_row;
        if (row >= 10 || prior.next_instruction != 0x83a5 || prior.next_target != 0x06f6
            || word(0x7c13) != plan.rows[row].position) return out;
        const auto digits = format_millennium_dos_energy_decimal(plan.rows[row].value, prior.energy_number_format, false);
        if (!digits.count || prior.energy_number_glyph >= digits.count) return out;
        const bool last = decimal(plan.rows[row].value, false);
        if (!out.ports.size()) return out;
        if (last) {
            put(0x7c13, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(plan.rows[row].position + 0x100U));
            next.energy_number_row++; next.energy_number_glyph = 0;
            next.energy_number_stage = row == 9 ? 3 : 1;
            next.next_instruction = row == 9 ? 0x83b4 : 0x839d;
            next.next_target = row == 9 ? 0 : 0x05e9;
        }
        break;
    }
    case 3: {
        const unsigned d = prior.energy_number_detail;
        if (d >= positions.size() || prior.next_instruction != (d ? calls[d] - 9U : 0x83b4U)) return out;
        scratch(positions[d], d == 0);
        next.energy_number_stage = 4; next.next_instruction = calls[d]; next.next_target = 0x05f1;
        break;
    }
    case 4: {
        const unsigned d = prior.energy_number_detail;
        if (d >= positions.size() || prior.next_instruction != calls[d] || prior.next_target != 0x05f1
            || word(0x7c13) != positions[d] || byte(0x7c16) != 14 || !position(positions[d], true)) return out;
        next.energy_number_glyph = 0;
        if (d == 1 || d == 3) {
            const auto format = byte(0x06db);
            if (!format || *format > 2) return out;
            next.energy_number_format = *format; next.energy_number_stage = 6;
            next.next_instruction = d == 1 ? 0x83f4 : 0x8416; next.next_target = 0x06e2;
        } else {
            next.energy_number_stage = 7;
            next.next_instruction = d == 0 ? 0x83e4 : d == 2 ? 0x8406 : 0x8428;
            next.next_target = 0x068a;
        }
        break;
    }
    case 7:
        if (prior.next_target != 0x068a || (prior.energy_number_detail != 0
            && prior.energy_number_detail != 2 && prior.energy_number_detail != 4)
            || prior.next_instruction != (prior.energy_number_detail == 0 ? 0x83e4
                : prior.energy_number_detail == 2 ? 0x8406 : 0x8428)) return out;
        put(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.energy_number_stage = 5; next.next_instruction = 0x069f; next.next_target = 0x05f7;
        break;
    case 5: {
        const unsigned d = prior.energy_number_detail, n = d == 0 ? 0U : d == 2 ? 1U : 2U;
        if ((d != 0 && d != 2 && d != 4) || prior.next_instruction != 0x069f || prior.next_target != 0x05f7) return out;
        const unsigned g = prior.energy_number_glyph, total = d == 0 ? 14U : 2U;
        if (g >= total) return out;
        const auto bank_segment = word(0x0116);
        if (!bank_segment || !*bank_segment) return out;
        const auto offset = static_cast<std::uint16_t>(d == 0 ? (g < 9 ? 0x06c3U + g : 0x06ccU) : 0x05beU + g);
        const auto draw = d == 0
            ? draw_millennium_dos_energy_batteries_text(game, bank, driver, memory, vga, prior.game_segment,
                *bank_segment, driver_segment, offset, static_cast<std::uint8_t>(g < 9 ? 0 : g - 9))
            : draw_millennium_dos_energy_unit_text(game, bank, driver, memory, vga, prior.game_segment,
                *bank_segment, driver_segment, offset);
        if (!draw.accepted) { r.error = draw.error; return out; }
        append(draw.effects); out.ports = draw.ports;
        if (!g) next.energy_number_background[n] = draw.background_pixels;
        if (g < (d == 0 ? 9U : 2U)) ++next.energy_number_text_drawn[n];
        if (g + 1U == total) {
            put(0x05ca, MemoryTransferElementWidth::word, d == 0 ? 0x06d0 : 0x05c1);
            put(0x05cc, MemoryTransferElementWidth::word, *bank_segment);
            next.energy_number_glyph = 0; next.energy_number_detail++;
            next.energy_number_stage = d == 4 ? 8 : 3;
            next.next_instruction = d == 4 ? 0x842b : d == 0 ? 0x83e7 : 0x8409;
            next.next_target = 0;
        } else ++next.energy_number_glyph;
        break;
    }
    case 6: {
        const unsigned d = prior.energy_number_detail;
        if ((d != 1 && d != 3) || prior.next_instruction != (d == 1 ? 0x83f4 : 0x8416)
            || prior.next_target != 0x06e2) return out;
        const auto digits = format_millennium_dos_energy_decimal(prior.energy_number_values[d == 1 ? 0 : 1],
            prior.energy_number_format, true);
        if (!digits.count || prior.energy_number_glyph >= digits.count) return out;
        const bool last = decimal(prior.energy_number_values[d == 1 ? 0 : 1], true);
        if (out.ports.empty()) return out;
        if (last) {
            next.energy_number_glyph = 0; next.energy_number_detail++;
            next.energy_number_stage = 3; next.next_instruction = d == 1 ? 0x83f7 : 0x8419; next.next_target = 0;
        }
        break;
    }
    default: return out;
    }
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosF4LabelPresentation millennium_dos_energy_presentation(
    const MillenniumDosPostGxSequenceCheckpoint& sequence, std::span<const AdmittedGameText> admitted) {
    MillenniumDosF4LabelPresentation view;
    view.generation = sequence.generation;
    for (unsigned n = 0; n < millennium_dos_energy_labels.size(); ++n) {
        const auto& label = millennium_dos_energy_labels[n];
        const auto drawn = sequence.energy_drawn[n];
        if (!drawn || drawn > label.size) continue;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == label.key && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == label.offset && t.source_size == label.size && t.original_text.size() == label.size;
        });
        if (token == admitted.end()) continue;
        view.selected_text.push_back({*token, label.x, label.y, static_cast<std::uint16_t>(label.size * 16U), 8,
            static_cast<std::uint16_t>(drawn * 16U), static_cast<std::uint8_t>(n == 3 ? 14 : 15),
            static_cast<std::uint8_t>(n == 3 ? 14 : 0), drawn == label.size, true, sequence.energy_background[n]});
    }
    constexpr std::array<std::string_view, 3> keys{
        "millennium.dos.energy.batteries", "millennium.dos.energy.kilowatts", "millennium.dos.energy.kilowatts"};
    constexpr std::array<unsigned, 3> offsets{0x06c3, 0x05be, 0x05be};
    constexpr std::array<std::uint16_t, 3> xs{0, 192, 192}, ys{56, 72, 88};
    for (unsigned n = 0; n < keys.size(); ++n) {
        const auto drawn = sequence.energy_number_text_drawn[n];
        const unsigned size = n == 0 ? 9U : 2U;
        if (!drawn || drawn > size) continue;
        const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
            return t.id == keys[n] && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == offsets[n] && t.source_size == size && t.original_text.size() == size;
        });
        if (token != admitted.end()) view.selected_text.push_back({*token, xs[n], ys[n],
            static_cast<std::uint16_t>(size * 16U), 8, static_cast<std::uint16_t>(drawn * 16U),
            14, 0, drawn == size, true, sequence.energy_number_background[n]});
    }
    return view;
}

// $836d–$837f. Each glyph completes through the installed EG6 driver before
// the next event. The following $5af1 graphics composition remains a boundary.
[[nodiscard]] inline MillenniumDosEnergyStep advance_millennium_dos_energy_render(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosEnergyStep out;
    auto& r = out.sequence;
    r.error = "Energy render requires the owned map caller and EG6 state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_energy_panel || !driver_segment) return out;
    if (prior.energy_phase == 9) return advance_millennium_dos_energy_numbers(game, bank, driver, memory,
        vga, driver_segment, prior);
    auto next = prior;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto owned = [&](unsigned start, unsigned count) {
        if (game.size() != 54391) return false;
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return false;
        return true;
    };
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    r.effects = {"millennium-energy-render-" + std::to_string(memory.revision()), true, {}};
    if ((prior.energy_phase == 0 && prior.next_instruction == 0x836d)
        || (prior.energy_phase == 2 && prior.next_instruction == 0x8373)) {
        const std::uint16_t index = prior.energy_phase == 0 ? 0xd1 : 0xd2;
        const auto plan = plan_millennium_dos_energy_text(game, bank, memory,
            prior.game_segment, word(prior.game_segment, 0x0116).value_or(0), index);
        if (!plan.accepted || prior.next_target != 0x068a || prior.ax != index) {
            r.error = plan.error; return out;
        }
        const auto bank_segment = word(prior.game_segment, 0x0116);
        const auto offset = bank_segment ? word(*bank_segment, index * 2U) : std::nullopt;
        if (!bank_segment || !offset) return out;
        put(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.helper_segment = *bank_segment; next.helper_offset = *offset; next.energy_repeat = 0;
        next.energy_phase = prior.energy_phase == 0 ? 1 : 3;
        next.next_instruction = 0x069f; next.next_target = 0x05f7;
    } else if ((prior.energy_phase == 1 || prior.energy_phase == 3)
        && prior.next_instruction == 0x069f && prior.next_target == 0x05f7) {
        const auto index = static_cast<std::uint16_t>(prior.energy_phase == 1 ? 0xd1 : 0xd2);
        r.error = "Energy text cursor requires owned bank bytes: phase=" + std::to_string(prior.energy_phase)
            + " segment=" + std::to_string(prior.helper_segment) + " offset=" + std::to_string(prior.helper_offset)
            + " repeat=" + std::to_string(prior.energy_repeat);
        const auto op = byte(prior.helper_segment, prior.helper_offset);
        if (!op || prior.helper_offset >= bank.size() || *op != bank[prior.helper_offset]) return out;
        if (*op == 0x16) {
            const auto position = word(prior.helper_segment, prior.helper_offset + 1U);
            if (!position || prior.energy_repeat || prior.helper_offset + 2U >= bank.size()
                || *position != (bank[prior.helper_offset + 1U] | (static_cast<unsigned>(bank[prior.helper_offset + 2U]) << 8U))) return out;
            const auto step = position_millennium_dos_f4_selected_text(game, driver, memory,
                prior.game_segment, driver_segment, *position, false, true);
            if (!step.accepted) { r.error = step.error; return out; }
            r.effects = step.effects; next.helper_offset += 3;
        } else {
            if (*op >= 0x20) {
                for (unsigned n = 0; n < millennium_dos_energy_labels.size(); ++n) {
                    const auto& label = millennium_dos_energy_labels[n];
                    if (prior.helper_offset < label.offset || prior.helper_offset >= label.offset + label.size) continue;
                    if (prior.energy_drawn[n] != prior.helper_offset - label.offset) return out;
                    if (!prior.energy_drawn[n]) {
                        // $dc1/$dc3 set both colours to 14 before the
                        // Stores label. The $dd5 stream restores 15/0.
                        const unsigned foreground = n == 3 ? 14U : 15U;
                        const unsigned background = n == 3 ? 14U : 0U;
                        if (word(driver_segment, 0x0688) != 0x0608U + 8U * foreground
                            || word(driver_segment, 0x068a) != 0x0608U + 8U * background) {
                            r.error = "Energy label colour differs from owned EG6 state"; return out;
                        }
                        auto& pixels = next.energy_background[n];
                        pixels.clear(); pixels.reserve(label.size * 16U * 8U);
                        for (unsigned row = 0; row < 8; ++row) {
                            for (unsigned col = 0; col < label.size * 2U; ++col) {
                                std::array<std::optional<std::uint8_t>, 4> planes;
                                for (unsigned p = 0; p < 4; ++p)
                                    planes[p] = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                                        static_cast<std::uint16_t>(p), (label.y + row) * 80U + label.x / 8U + col});
                                if (!std::ranges::all_of(planes, [](const auto& p) { return p.has_value(); })) return out;
                                for (unsigned bit = 0; bit < 8; ++bit) {
                                    std::uint8_t pixel = 0;
                                    for (unsigned p = 0; p < 4; ++p)
                                        pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                                    pixels.push_back(pixel);
                                }
                            }
                        }
                    }
                    ++next.energy_drawn[n];
                    break;
                }
            }
            const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
                prior.game_segment, prior.helper_segment, driver_segment, index, prior.helper_offset,
                false, true, prior.energy_repeat);
            if (!step.accepted) { r.error = step.error; return out; }
            r.effects = step.effects; out.ports = step.ports;
            next.helper_offset = step.next_offset;
            if (step.next_offset == prior.helper_offset) ++next.energy_repeat;
            else next.energy_repeat = 0;
            if (step.complete) {
                put(0x05ca, MemoryTransferElementWidth::word, step.next_offset);
                put(0x05cc, MemoryTransferElementWidth::word, prior.helper_segment);
                next.energy_phase = prior.energy_phase == 1 ? 2 : 4;
                next.next_instruction = prior.energy_phase == 1 ? 0x8373 : 0x8379;
                next.next_target = prior.energy_phase == 1 ? 0x068a : 0x0bd7;
                next.ax = prior.energy_phase == 1 ? 0xd2 : 0;
            }
        }
    } else if (prior.energy_phase == 4 && prior.next_instruction == 0x8379 && prior.next_target == 0x0bd7) {
        if (!owned(0x8379, 9) || !owned(0x0bd7, 8) || byte(prior.game_segment, 0x07d8) != 0) return out;
        next.energy_phase = 5; next.next_instruction = 0x837c; next.next_target = 0x863c;
    } else if (prior.energy_phase == 5 && prior.next_instruction == 0x837c && prior.next_target == 0x863c) {
        const auto calculation = plan_millennium_dos_energy_calculation(game, memory, prior.game_segment, 0x863c);
        if (!calculation.accepted) { r.error = calculation.error; return out; }
        for (const auto& w : calculation.writes)
            put(w.offset, w.word ? MemoryTransferElementWidth::word : MemoryTransferElementWidth::byte, w.value);
        next.energy_phase = 6; next.next_instruction = 0x837f; next.next_target = 0x5af1;
    } else if (prior.energy_phase == 6 && prior.next_instruction == 0x837f && prior.next_target == 0x5af1) {
        if (!owned(0x5ae9, 0x36) || !owned(0x5b3a, 0x4b)
            || word(prior.game_segment, 0x4109) != 3 || word(prior.game_segment, 0x55ac) != 3) return out;
        // $5af3 loads SI, and $5afa calls $5b04. The direct GX call
        // bypasses $5b1f's descriptor selection.
        next.energy_phase = 7; next.si = 0x5ae9; next.ax = 0x89;
        next.next_instruction = 0x5b05; next.next_target = 0x44a6;
    } else {
        r.error += ": phase=" + std::to_string(prior.energy_phase)
            + " ip=" + std::to_string(prior.next_instruction)
            + " target=" + std::to_string(prior.next_target);
        return out;
    }
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
