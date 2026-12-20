#pragma once

#include "engine/millennium_dos_planet_info_render.hpp"

namespace eon {

struct MillenniumDosPlanetIndexedTextStep {
    MillenniumDosPlanetTextStep step;
    std::vector<std::uint8_t> background_pixels;
    std::uint16_t source_offset = 0, source_size = 0;
};

// The initial source record selects $eb at $84ab. $84c1 selects
// $70 + the owned life byte. The caller retains the first glyph's preimage
// for localized presentation and commits effects and ports together.
[[nodiscard]] inline MillenniumDosPlanetIndexedTextStep advance_millennium_dos_planet_indexed_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t eg6,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPlanetIndexedTextStep out;
    auto& r = out.step.sequence;
    r.error = "Planet indexed text requires the owned initial record and plain source stream";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_planet_panel) {
        r.error += " (sequence)";
        return out;
    }
    if (!eg6 || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed) {
        r.error += " (video mode=" + std::to_string(vga.current_mode) + ", eg6=" + std::to_string(eg6) + ")";
        return out;
    }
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
    if (!data || !*data || driver.size() != 2040 || to_hex(sha256(driver))
        != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") {
        r.error += " (data=" + (data ? std::to_string(*data) : std::string("unowned"))
            + ", driver size=" + std::to_string(driver.size()) + ")";
        return out;
    }
    const auto plan = plan_millennium_dos_planet_info_numbers(
        game, bank, memory, prior.game_segment, *data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted) { r.error = plan.error; return out; }
    const bool first = prior.ax == 0xeb;
    if ((plan.calls[3].argument != 0xeb && plan.calls[3].argument != 0xf1)
        || plan.calls[5].argument < 0x70 || plan.calls[5].argument > 0x76
        || (first && plan.calls[3].argument != 0xeb)) {
        r.error = "Planet indexed text selection is outside the admitted branches"; return out;
    }
    const auto life_index = static_cast<std::uint8_t>(plan.calls[5].argument);
    if (!first && prior.ax != life_index) {
        r.error = "Planet indexed text life selection differs from the owned record: AX="
            + std::to_string(prior.ax) + " life=" + std::to_string(life_index);
        return out;
    }
    const std::uint16_t index = first ? 0xeb : life_index;
    const auto life = millennium_dos_planet_life_text[life_index - 0x70U];
    const std::uint16_t start = first ? 0x0f3f : life.offset;
    const std::uint16_t size = first ? 4 : life.size;
    const unsigned slot = first ? 0U : 1U;
    const std::uint16_t position = first ? 0x150c : 0x160c;
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> expected) {
        for (unsigned i = 0; i < expected.size(); ++i) if (byte(seg, at + i) != expected[i]) return false;
        return true;
    };
    if (word(*data, index * 2U) != start || start + size >= bank.size()
        || !matches(*data, start, bank.subspan(start, size + 1U)) || bank[start + size] != 0) {
        r.error = "Planet indexed text source pointer or stream is not owned"; return out;
    }
    if (word(0, 0x024c) != 0 || word(0, 0x024e) != eg6) {
        r.error = "Planet indexed text INT93 vector is not owned"; return out;
    }
    if (!matches(prior.game_segment, 0x077e, game.subspan(0x67e, 0x3f))) {
        r.error = "Planet indexed text game character helper differs from source"; return out;
    }
    if (!matches(eg6, 0, driver.first(31)) || !matches(eg6, 0x27, driver.subspan(0x27, 20))) {
        r.error = "Planet indexed text EG6 code differs from source"; return out;
    }
    for (unsigned i = 0; i < size; ++i) if (bank[start + i] < 0x20 || bank[start + i] >= 0x80) {
        r.error = "Planet indexed text contains an unadmitted control or character at "
            + std::to_string(start + i) + " value=" + std::to_string(bank[start + i]);
        return out;
    }
    out.source_offset = start; out.source_size = size;
    r.effects = {"millennium-planet-indexed-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width, value);
    };
    auto next = prior;
    if (!first && prior.next_instruction == 0x84c1 && prior.next_target == 0x068a) {
        if (prior.planet_life_index != life_index) return out;
    }
    const unsigned origin = (position >> 8U) * 640U + (position & 255U) * 2U;
    if (prior.next_target == 0x068a && prior.next_instruction == (first ? 0x84ab : 0x84c1)) {
        if (word(eg6, 0x20) != origin || word(eg6, 0x688) != 0x0628
            || prior.planet_indexed_drawn[slot] || !prior.planet_indexed_background[slot].empty()) {
            r.error = "Planet indexed text position or foreground is not owned"; return out;
        }
        dos(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.helper_segment = *data; next.helper_offset = start;
    } else {
        if (prior.next_instruction != 0x069f || prior.next_target != 0x05f7
            || prior.helper_segment != *data || prior.helper_offset < start
            || prior.helper_offset > start + size || byte(prior.game_segment, 0x05c8) != 1) return out;
        const unsigned glyph = prior.helper_offset - start;
        if (word(eg6, 0x20) != origin + glyph * 2U || word(eg6, 0x688) != 0x0628
            || prior.planet_indexed_drawn[slot] != glyph
            || (glyph && prior.planet_indexed_background[slot].size() != size * 16U * 8U)) return out;
        if (glyph == size) {
            dos(0x05ca, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(start + size + 1U));
            dos(0x05cc, MemoryTransferElementWidth::word, *data);
            next.helper_offset = static_cast<std::uint16_t>(start + size + 1U);
            next.next_instruction = first ? 0x84ae : 0x84c4; next.next_target = 0;
            r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
        }
        constexpr unsigned required = (1U << 1U) | (1U << 5U) | (1U << 8U);
        if (vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
            || (vga.ega_mode_graphics_controller_known_mask & required) != required
            || vga.ega_mode_graphics_controller_registers[1]
            || (vga.ega_mode_graphics_controller_registers[5] & 0x0bU)
            || vga.ega_mode_graphics_controller_registers[8] != 0xff) return out;
        const auto cursor = word(eg6, 0x20), bg = word(eg6, 0x68a);
        if (!cursor || !bg || (*bg != 0x798 && (*bg < 0x608 || *bg > 0x680 || (*bg - 0x608U) % 8U))) return out;
        const auto ch = bank[start + glyph];
        const unsigned font = 0x58U + (ch - 0x20U) * 16U;
        if (font + 16U > driver.size() || !matches(eg6, font, driver.subspan(font, 16))) return out;
        try {
            MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), eg6, eg6, 0});
            const auto handler = session.profile().handler_offsets[2];
            if (handler + 17U > driver.size() || !matches(eg6, handler, driver.subspan(handler, 17))) return out;
            MillenniumDosInt93EgaDrawObservation draw;
            draw.sequence = 1; draw.handler_segment = eg6; draw.handler_offset = handler;
            draw.ah = 2; draw.al = ch; draw.cursor_word = *cursor;
            for (unsigned p = 0; p < 4; ++p) {
                const auto f = word(eg6, 0x628U + p * 2U), b = word(eg6, *bg + p * 2U);
                if (!f || !b) return out;
                draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
            }
            for (unsigned y = 0; y < 8; ++y) {
                const unsigned at = *cursor + y * 80U;
                const auto lo = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at});
                const auto hi = memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at + 1U});
                if (!lo || !hi) return out;
                draw.read_plane0_words[y] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            }
            if (!glyph) {
                for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < size * 2U; ++x) {
                    std::array<std::optional<std::uint8_t>, 4> planes;
                    for (unsigned p = 0; p < 4; ++p) planes[p] = memory.read_byte({
                        NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), *cursor + y * 80U + x});
                    for (const auto& plane : planes) if (!plane) return out;
                    for (unsigned bit = 0; bit < 8; ++bit) {
                        std::uint8_t pixel = 0;
                        for (unsigned p = 0; p < 4; ++p)
                            pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                        out.background_pixels.push_back(pixel);
                    }
                }
            }
            const auto rendered = session.observe_ega_draw(draw);
            for (const auto& w : rendered.driver_writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
            for (const auto& w : rendered.plane_writes) put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset},
                MemoryTransferElementWidth::word, w.value);
            out.step.ports = rendered.port_writes;
            if (!glyph) next.planet_indexed_background[slot] = out.background_pixels;
            ++next.planet_indexed_drawn[slot];
            ++next.helper_offset;
        } catch (const std::exception& e) { r.error = e.what(); return out; }
    }
    next.next_instruction = 0x069f; next.next_target = 0x05f7;
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

// $84ae restores SI, $84b0 adds one row to the scratch position, and
// $84b6 executes $5f1 before $84c1 selects the life-type string.
[[nodiscard]] inline MillenniumDosPlanetTextStep position_millennium_dos_planet_life(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory, std::uint16_t eg6,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPlanetTextStep out;
    auto& r = out.sequence;
    r.error = "Planet life position requires the completed owned $eb stream";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.next_instruction != 0x84ae
        || prior.next_target || (prior.ax != 0xeb && prior.ax != 0xf1)
        || prior.planet_indexed_drawn[0] != (prior.ax == 0xf1 ? 18 : 4)
        || prior.planet_indexed_drawn[1]
        || prior.planet_indexed_background[0].size() != (prior.ax == 0xf1 ? 1152U : 512U)
        || prior.planet_indexed_second_background.size() != (prior.ax == 0xf1 ? 1152U : 0U)
        || !prior.planet_indexed_background[1].empty() || !eg6 || driver.size() != 2040
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")
        return out;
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
    const std::uint16_t end = prior.ax == 0xf1 ? 0x0f8b : 0x0f44;
    if (!data || !*data || prior.helper_segment != *data || prior.helper_offset != end
        || word(prior.game_segment, 0x05ca) != end || word(prior.game_segment, 0x05cc) != *data
        || word(prior.game_segment, 0x7c13) != 0x150c || byte(prior.game_segment, 0x7c16) != 4
        || word(eg6, 0x20) != (prior.ax == 0xf1 ? 0x194e : 0x34a0)
        || word(eg6, 0x688) != (prior.ax == 0xf1 ? 0x0680 : 0x0628)) return out;
    const auto plan = plan_millennium_dos_planet_info_numbers(
        game, bank, memory, prior.game_segment, *data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted || plan.calls[3].argument != prior.ax || plan.calls[5].argument < 0x70
        || plan.calls[5].argument > 0x76
        || byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0 || word(0, 0x024e) != eg6)
        return out;
    for (const auto& [start, count] : {std::pair{0x073cU, 0x42U}, {0x04efU, 0x2aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    const auto color = set_millennium_dos_analysis_color(game, driver, memory,
        prior.game_segment, eg6, false, 4);
    if (!color.accepted) { r.error = color.error; return out; }
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), eg6, eg6, 0});
        const auto handler = session.profile().handler_offsets[3];
        for (unsigned i = 0; i < 17; ++i) if (byte(eg6, handler + i) != driver[handler + i]) return out;
        const auto call = session.observe_call({1, eg6, handler, 3, 0, 0x3718, 0});
        r.effects = {"millennium-planet-life-position-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
            r.effects.effects.push_back({r.effects.effects.size() + 1U, loc, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        for (auto e : color.effects.effects) {
            e.order = r.effects.effects.size() + 1U; r.effects.effects.push_back(e);
        }
        const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width, value);
        };
        dos(0x7c13, MemoryTransferElementWidth::word, 0x160c);
        dos(0x05c8, MemoryTransferElementWidth::byte, 1);
        dos(0x05ca, MemoryTransferElementWidth::word, 0x7c18);
        dos(0x05cc, MemoryTransferElementWidth::word, prior.game_segment);
        r.checkpoint = prior; r.checkpoint.next_instruction = 0x84c1; r.checkpoint.next_target = 0x068a;
        r.checkpoint.ax = plan.calls[5].argument;
        r.checkpoint.planet_life_index = static_cast<std::uint8_t>(plan.calls[5].argument);
        r.checkpoint.helper_segment = prior.game_segment; r.checkpoint.helper_offset = 0x7c18;
        r.accepted = true; r.error.clear(); return out;
    } catch (const std::exception& e) { r.error = e.what(); return out; }
}

} // namespace eon
