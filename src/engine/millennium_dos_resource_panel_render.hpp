#pragma once

#include "engine/millennium_dos_resource_panel_plan.hpp"
#include "engine/millennium_dos_analysis_short.hpp"
#include "engine/millennium_dos_energy_numbers.hpp"

namespace eon {

struct MillenniumDosResourcePanelStep {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
};

// $7c2c draws each name followed by its record word. The second loop
// $81b7 draws a scaled low byte when its high product is nonzero.
// Each operation must be committed before advancing to the next one.
[[nodiscard]] inline MillenniumDosResourcePanelStep advance_millennium_dos_resource_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> gx, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t eg6, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosResourcePanelStep out;
    auto& r = out.sequence;
    r.error = "Resource text requires the owned row, source and EG6 state";
    if (!prior.map_resource_panel || !prior.map_navigation || prior.resource_row >= 15
        || (prior.resource_phase != 1 && prior.resource_phase != 2)) return out;
    const auto plan = plan_millennium_dos_resource_panel(game, bank, gx, memory, prior);
    if (!plan.accepted) { r.error = plan.error; return out; }
    const auto& row = plan.rows[prior.resource_row];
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
    if (!data || !*data || !eg6 || !vga.function_zero_complete || vga.current_mode != 0x0e
        || vga.original_bios_observed) return out;
    auto next = prior;
    r.effects = {"millennium-resource-text-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U, loc, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width, value);
    };
    const auto append = [&](const NativeRuntimeEffectBatch& effects) {
        for (const auto& effect : effects.effects) put(effect.location, effect.width,
            static_cast<std::uint16_t>(effect.value));
    };
    const auto finish_row = [&] {
        next.resource_glyph = 0;
        next.resource_stage = prior.resource_phase == 1 ? 0 : 3;
        if (++next.resource_row == 15) {
            next.resource_row = 0;
            ++next.resource_phase;
            next.resource_stage = next.resource_phase == 2 ? 3 : 0;
            next.next_instruction = next.resource_phase == 2 ? 0x81b7 : 0x820d;
        } else next.next_instruction = prior.resource_phase == 1 ? 0x7c41 : 0x81e7;
        next.next_target = 0;
    };
    if (prior.resource_stage == 0 || prior.resource_stage == 3) {
        const bool label = prior.resource_stage == 0;
        if ((label && (prior.resource_phase != 1 || (prior.next_instruction != 0x81b4
                    && prior.next_instruction != 0x7c41)))
            || (!label && (prior.next_instruction != 0x7c51 && prior.next_instruction != 0x81b7
                    && prior.next_instruction != 0x81e7))) return out;
        if (!label && prior.resource_phase == 2 && ((row.value & 255U) * 100U >> 8U) == 0) {
            finish_row();
        } else {
            const auto position = label ? row.label_position
                : prior.resource_phase == 1 ? row.number_position : row.extra_position;
            const auto pos = position_millennium_dos_f4_selected_text(game, driver, memory,
                prior.game_segment, eg6, position, false, false, true);
            if (!pos.accepted) { r.error = pos.error; return out; }
            append(pos.effects);
            dos(0x7c13, MemoryTransferElementWidth::word, position);
            dos(0x7c16, MemoryTransferElementWidth::byte, label ? 15 : 12);
            next.resource_stage = label ? 1 : 4;
            next.next_instruction = label ? 0x7c46 : prior.resource_phase == 1 ? 0x7c58 : 0x81fa;
            next.next_target = label ? 0x068a : 0x06e2;
        }
    } else if (prior.resource_stage == 1) {
        if (prior.resource_phase != 1 || prior.next_instruction != 0x7c46 || prior.next_target != 0x068a)
            return out;
        dos(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.helper_segment = *data; next.helper_offset = row.offset;
        next.resource_stage = 2; next.next_instruction = 0x069f; next.next_target = 0x05f7;
    } else if (prior.resource_stage == 2) {
        if (prior.resource_phase != 1 || prior.next_instruction != 0x069f || prior.next_target != 0x05f7
            || prior.helper_segment != *data || prior.resource_glyph > row.size
            || prior.helper_offset != row.offset + prior.resource_glyph
            || prior.resource_drawn[prior.resource_row] != prior.resource_glyph) return out;
        const auto glyph = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
            prior.game_segment, *data, eg6, row.index, prior.helper_offset, false, false, 0, false, true);
        if (!glyph.accepted) { r.error = glyph.error; return out; }
        append(glyph.effects); out.ports = glyph.ports;
        if (glyph.complete) {
            dos(0x05ca, MemoryTransferElementWidth::word, glyph.next_offset);
            dos(0x05cc, MemoryTransferElementWidth::word, *data);
            next.helper_offset = glyph.next_offset; next.resource_glyph = 0; next.resource_stage = 3;
            next.next_instruction = 0x7c51; next.next_target = 0;
        } else {
            if (!prior.resource_glyph) {
                const auto cursor = word(eg6, 0x20);
                const auto foreground = word(eg6, 0x688);
                if (!cursor || !foreground || *foreground < 0x608 || *foreground > 0x680
                    || (*foreground - 0x608U) % 8U) return out;
                const auto color = static_cast<std::uint8_t>((*foreground - 0x608U) / 8U);
                if (prior.resource_row && prior.resource_foreground != color) return out;
                next.resource_foreground = color;
                auto& background = next.resource_background[prior.resource_row];
                if (!background.empty()) return out;
                for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < row.size * 2U; ++x) {
                    std::array<std::optional<std::uint8_t>, 4> planes;
                    for (unsigned p = 0; p < 4; ++p) planes[p] = memory.read_byte({
                        NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), *cursor + y * 80U + x});
                    for (const auto& plane : planes) if (!plane) return out;
                    for (unsigned bit = 0; bit < 8; ++bit) {
                        std::uint8_t pixel = 0;
                        for (unsigned p = 0; p < 4; ++p)
                            pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                        background.push_back(pixel);
                    }
                }
            }
            ++next.resource_glyph; ++next.resource_drawn[prior.resource_row];
            next.helper_offset = glyph.next_offset;
        }
    } else if (prior.resource_stage == 4) {
        if (prior.next_target != 0x06e2 || prior.next_instruction != (prior.resource_phase == 1 ? 0x7c58 : 0x81fa))
            return out;
        const auto value = prior.resource_phase == 1 ? row.label_value
            : static_cast<std::uint16_t>((row.value & 255U) * 6000U / 256U);
        const auto flag = byte(prior.game_segment, 0x06db);
        if (!flag || *flag > 2) return out;
        const auto format = prior.resource_glyph ? prior.resource_format : *flag;
        const auto digits = format_millennium_dos_energy_decimal(value, format, true);
        if (!digits.count || prior.resource_glyph >= digits.count) return out;
        const auto ch = digits.glyphs[prior.resource_glyph];
        const auto draw = draw_millennium_dos_analysis_digit(game, driver, memory, vga,
            prior.game_segment, eg6, ch);
        if (!draw.accepted) { r.error = draw.error; return out; }
        append(draw.effects); out.ports = draw.ports;
        next.resource_format = format;
        const bool last = prior.resource_glyph + 1U == digits.count;
        if (last || (ch >= '1' && ch <= '9'))
            dos(0x06db, MemoryTransferElementWidth::byte, last ? 0 : 1);
        if (last) finish_row(); else ++next.resource_glyph;
    } else return out;
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
