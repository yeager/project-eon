#pragma once

#include "engine/millennium_dos_planet_indexed_text.hpp"

namespace eon {

// $84ab can select $f1 when the record word is $11. Its controls
// reposition two independent lines; the stream is not a plain material name.
[[nodiscard]] inline MillenniumDosPlanetTextStep advance_millennium_dos_planet_failsafe(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t eg6,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPlanetTextStep out;
    auto& r = out.sequence;
    r.error = "Planet $f1 requires the owned two-line source stream";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_planet_panel || prior.ax != 0xf1) return out;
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
    if (!plan.accepted || plan.calls[3].argument != 0xf1
        || plan.calls[5].argument < 0x70 || plan.calls[5].argument > 0x76
        || bank[0x1e2] != 0x70 || bank[0x1e3] != 0x0f || word(*data, 0x1e2) != 0x0f70
        || !eg6 || word(0, 0x024c) != 0 || word(0, 0x024e) != eg6) return out;
    for (unsigned i = 0x0f70; i <= 0x0f8a; ++i) if (byte(*data, i) != bank[i]) return out;
    auto next = prior;
    r.effects = {"millennium-planet-failsafe-" + std::to_string(memory.revision()), true, {}};
    const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (prior.next_instruction == 0x84ab && prior.next_target == 0x068a) {
        if (prior.planet_indexed_drawn[0] || prior.planet_indexed_drawn[1]
            || !prior.planet_indexed_background[0].empty() || !prior.planet_indexed_background[1].empty()
            || !prior.planet_indexed_second_background.empty() || word(eg6, 0x20) != 0x3498
            || word(eg6, 0x688) != 0x0628) return out;
        dos(0x05c8, MemoryTransferElementWidth::byte, 1);
        next.helper_segment = *data; next.helper_offset = 0x0f70;
        next.next_instruction = 0x069f; next.next_target = 0x05f7;
    } else {
        if (prior.next_instruction != 0x069f || prior.next_target != 0x05f7
            || prior.helper_segment != *data || prior.helper_offset < 0x0f70 || prior.helper_offset > 0x0f8a
            || byte(prior.game_segment, 0x05c8) != 1) return out;
        const unsigned at = prior.helper_offset;
        const bool first = at >= 0x0f75 && at <= 0x0f7e;
        const bool second = at >= 0x0f81 && at <= 0x0f8a;
        if (!(at == 0x0f70 || at == 0x0f72 || first || at == 0x0f7e || second)) return out;
        const unsigned drawn = at < 0x0f75 ? 0U : first ? at - 0x0f75U : 9U + at - 0x0f81U;
        if (prior.planet_indexed_drawn[0] != drawn || prior.planet_indexed_drawn[1]
            || !prior.planet_indexed_background[1].empty()
            || (drawn && prior.planet_indexed_background[0].size() != 1152)
            || (drawn > 9 && prior.planet_indexed_second_background.size() != 1152)) return out;
        const unsigned cursor = at <= 0x0f72 ? 0x3498U : first
            ? 0x16bcU + (at - 0x0f75U) * 2U : 0x193cU + (at - 0x0f81U) * 2U;
        if (word(eg6, 0x20) != cursor || word(eg6, 0x688) != (at == 0x0f70 ? 0x0628 : 0x0680)) return out;
        if (at == 0x0f8a) {
            dos(0x05ca, MemoryTransferElementWidth::word, 0x0f8b);
            dos(0x05cc, MemoryTransferElementWidth::word, *data);
            next.helper_offset = 0x0f8b; next.next_instruction = 0x84ae; next.next_target = 0;
        } else {
            if (at == 0x0f75 || at == 0x0f81) {
                std::vector<std::uint8_t> pixels;
                for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 18; ++x) {
                    std::array<std::optional<std::uint8_t>, 4> planes;
                    for (unsigned p = 0; p < 4; ++p) planes[p] = memory.read_byte({
                        NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), cursor + y * 80U + x});
                    for (const auto& p : planes) if (!p) return out;
                    for (unsigned bit = 0; bit < 8; ++bit) {
                        std::uint8_t pixel = 0;
                        for (unsigned p = 0; p < 4; ++p)
                            pixel |= static_cast<std::uint8_t>(((*planes[p] >> (7U - bit)) & 1U) << p);
                        pixels.push_back(pixel);
                    }
                }
                if (at == 0x0f75) next.planet_indexed_background[0] = std::move(pixels);
                else next.planet_indexed_second_background = std::move(pixels);
            }
            const auto operation = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga,
                prior.game_segment, *data, eg6, 0xf1, static_cast<std::uint16_t>(at), true, false, 0, true);
            if (!operation.accepted) { r.error = operation.error; return out; }
            r.effects = operation.effects; out.ports = operation.ports;
            if ((at >= 0x0f75 && at < 0x0f7e) || (at >= 0x0f81 && at < 0x0f8a))
                ++next.planet_indexed_drawn[0];
            next.helper_offset = operation.next_offset;
        }
    }
    r.checkpoint = next; r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
