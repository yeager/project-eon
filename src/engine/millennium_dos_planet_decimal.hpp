#pragma once

#include "engine/millennium_dos_planet_indexed_text.hpp"

namespace eon {

// $84c4–$84e9: capacity and population use the same $6e2 word
// formatter. Each step commits one position or one transparent glyph.
[[nodiscard]] inline MillenniumDosPlanetTextStep advance_millennium_dos_planet_decimal(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t eg6,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPlanetTextStep out;
    auto& r = out.sequence;
    r.error = "Planet decimal requires the owned life return or word formatter";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_planet_panel
        || (prior.planet_indexed_drawn[0] != 4 && prior.planet_indexed_drawn[0] != 18)
        || prior.planet_life_index < 0x70 || prior.planet_life_index > 0x76
        || prior.planet_indexed_drawn[1]
            != millennium_dos_planet_life_text[prior.planet_life_index - 0x70U].size) return out;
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
    const auto plan = plan_millennium_dos_planet_info_numbers(
        game, bank, memory, prior.game_segment, *data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted || (plan.calls[3].argument != 0xeb && plan.calls[3].argument != 0xf1)
        || plan.calls[5].argument < 0x70 || plan.calls[5].argument > 0x76
        || prior.planet_life_index != plan.calls[5].argument
        || !eg6 || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    if (prior.planet_indexed_drawn[0] != (plan.calls[3].argument == 0xf1 ? 18 : 4)) return out;
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width, value);
    };
    auto next = prior;
    r.effects = {"millennium-planet-decimal-" + std::to_string(memory.revision()), true, {}};
    const bool capacity_position = prior.next_instruction == 0x84c4 && !prior.next_target;
    const bool population_position = prior.next_instruction == 0x84d9 && !prior.next_target;
    if (capacity_position || population_position) {
        if (prior.planet_decimal_field != (capacity_position ? 0 : 1)) return out;
        if (!capacity_position && prior.ax != plan.calls[7].argument) return out;
        if (capacity_position && (prior.ax != prior.planet_life_index || prior.helper_segment != *data
            || prior.helper_offset != 0x081e || word(prior.game_segment, 0x05ca) != 0x081e
            || word(prior.game_segment, 0x05cc) != *data)) return out;
        if (word(prior.game_segment, 0x7c13) != (capacity_position ? 0x160c : 0x170c)
            || byte(prior.game_segment, 0x7c16) != 4
            || word(eg6, 0x20) != (capacity_position ? 0x3724 : 0x39a2)
            || word(eg6, 0x688) != 0x0628 || byte(prior.game_segment, 0x06db) != 0
            || byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0 || word(0, 0x024e) != eg6) return out;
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
            const auto call = session.observe_call({1, eg6, handler, 3, 0,
                static_cast<std::uint16_t>(capacity_position ? 0x3998 : 0x3c18), 0});
            for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
            for (auto e : color.effects.effects) {
                e.order = r.effects.effects.size() + 1U; r.effects.effects.push_back(e);
            }
            dos(0x7c13, MemoryTransferElementWidth::word, capacity_position ? 0x170c : 0x180c);
            dos(0x05c8, MemoryTransferElementWidth::byte, 1);
            dos(0x05ca, MemoryTransferElementWidth::word, 0x7c18);
            dos(0x05cc, MemoryTransferElementWidth::word, prior.game_segment);
            next.helper_segment = prior.game_segment; next.helper_offset = 0x7c18;
            next.planet_decimal_field = capacity_position ? 1 : 2;
            next.next_instruction = capacity_position ? 0x84d6 : 0x84e6;
            next.next_target = 0x06e2; next.ax = plan.calls[capacity_position ? 7 : 9].argument;
            r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
        } catch (const std::exception& e) { r.error = e.what(); return out; }
    }
    constexpr std::array<std::uint16_t, 4> calls{0x06f3, 0x06fd, 0x0707, 0x0712};
    unsigned glyph = 0;
    if (prior.next_instruction == 0x84d6 || prior.next_instruction == 0x84e6) {
        if (prior.next_target != 0x06e2) return out;
    } else {
        const auto it = std::ranges::find(calls, prior.next_instruction);
        if (it == calls.end()) return out;
        glyph = static_cast<unsigned>(it - calls.begin()) + 1U;
        if (prior.next_target != (glyph == 4 ? 0x077e : 0x0715)) return out;
    }
    const auto cursor = word(eg6, 0x20);
    if (!cursor || *cursor < glyph * 2U) return out;
    const bool capacity = *cursor == 0x3998U + glyph * 2U;
    const bool population = *cursor == 0x3c18U + glyph * 2U;
    if ((!capacity && !population) || (glyph == 0
            && prior.next_instruction != (capacity ? 0x84d6 : 0x84e6))
        || prior.planet_decimal_field != (capacity ? 1 : 2)
        || prior.ax != plan.calls[capacity ? 7 : 9].argument
        || prior.helper_segment != prior.game_segment || prior.helper_offset != 0x7c18
        || word(prior.game_segment, 0x7c13) != (capacity ? 0x170c : 0x180c)
        || word(eg6, 0x688) != 0x0628 || byte(prior.game_segment, 0x05c8) != 1) return out;
    const auto digits = format_millennium_dos_energy_decimal(prior.ax, 0, true);
    if (digits.count != 5) return out;
    const auto flag = byte(prior.game_segment, 0x06db);
    std::uint8_t expected_flag = 0;
    for (unsigned i = 0; i < glyph; ++i)
        if (digits.glyphs[i] >= '1' && digits.glyphs[i] <= '9') expected_flag = 1;
    if (!flag || *flag != expected_flag) return out;
    const auto draw = draw_millennium_dos_analysis_digit(game, driver, memory, vga,
        prior.game_segment, eg6, digits.glyphs[glyph]);
    if (!draw.accepted) { r.error = draw.error; return out; }
    r.effects = draw.effects; out.ports = draw.ports;
    if (glyph == 4) {
        dos(0x06db, MemoryTransferElementWidth::byte, 0);
        next.next_instruction = capacity ? 0x84d9 : 0x84e9; next.next_target = 0;
    } else {
        if (digits.glyphs[glyph] >= '1' && digits.glyphs[glyph] <= '9')
            dos(0x06db, MemoryTransferElementWidth::byte, 1);
        next.next_instruction = calls[glyph]; next.next_target = glyph == 3 ? 0x077e : 0x0715;
    }
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
