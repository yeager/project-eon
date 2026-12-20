#pragma once

#include "engine/millennium_dos_planet_info_render.hpp"

namespace eon {

// The first $8489/$8497 pair writes the record's single decimal digit.
// The next $84a2 position precedes the indexed material stream. Keep that
// stream outside this helper until its visible text has been admitted.
[[nodiscard]] inline MillenniumDosPlanetTextStep advance_millennium_dos_planet_first_number(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t eg6,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPlanetTextStep out;
    auto& r = out.sequence;
    r.error = "Planet first number requires the owned positioning or digit call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_planet_panel)
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto lo = byte(0x0116), hi = byte(0x0117);
    if (!lo || !hi) return out;
    const auto data = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto plan = plan_millennium_dos_planet_info_numbers(
        game, bank, memory, prior.game_segment, data, 0x8477, 0x068a, 0xd0);
    if (!plan.accepted) { r.error = plan.error; return out; }
    if (prior.next_target == 0x05f1
        && (prior.next_instruction == 0x8489 || prior.next_instruction == 0x84a2)) {
        const std::uint16_t pos = prior.next_instruction == 0x8489 ? 0x140c : 0x150c;
        if (byte(0x7c13) != static_cast<std::uint8_t>(pos)
            || byte(0x7c14) != static_cast<std::uint8_t>(pos >> 8U)
            || byte(0x7c16) != 4) return out;
        if (!eg6 || !prior.game_segment || game.size() != 54391 || driver.size() != 2040
            || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")
            return out;
        const auto dos_byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
            if (at > 0xffffU) return std::nullopt;
            return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
        };
        for (const auto& [start, count] : {std::pair{0x073cU, 0x42U}, {0x04efU, 0x2aU}})
            for (unsigned i = 0; i < count; ++i)
                if (dos_byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
        if (byte(0xda05) != 4 || dos_byte(0, 0x024c) != 0 || dos_byte(0, 0x024d) != 0
            || dos_byte(0, 0x024e) != static_cast<std::uint8_t>(eg6)
            || dos_byte(0, 0x024f) != static_cast<std::uint8_t>(eg6 >> 8U)) return out;
        const auto color = set_millennium_dos_analysis_color(game, driver, memory,
            prior.game_segment, eg6, false, 4);
        if (!color.accepted) { r.error = color.error; return out; }
        try {
            MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), eg6, eg6, 0});
            const auto handler = session.profile().handler_offsets[3];
            for (unsigned i = 0; i < 17; ++i)
                if (dos_byte(eg6, handler + i) != driver[handler + i]) return out;
            const auto cursor = static_cast<std::uint16_t>((pos >> 8U) * 640U + (pos & 255U) * 2U);
            const auto call = session.observe_call({1, eg6, handler, 3, 0, cursor, 0});
            r.effects = {"millennium-planet-number-position-" + std::to_string(memory.revision()), true, {}};
            const auto put = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
                r.effects.effects.push_back({r.effects.effects.size() + 1U, loc, width,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            const auto append = [&](const NativeRuntimeEffectBatch& batch) {
                for (auto e : batch.effects) {
                    e.order = r.effects.effects.size() + 1U; r.effects.effects.push_back(e);
                }
            };
            for (const auto& w : call.writes) put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
            append(color.effects);
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
                MemoryTransferElementWidth::byte, 1);
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, 0x7c18);
            put({NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05cc},
                MemoryTransferElementWidth::word, prior.game_segment);
            r.checkpoint = prior;
            r.checkpoint.next_instruction = pos == 0x140c ? 0x8497 : 0x84ab;
            r.checkpoint.next_target = pos == 0x140c ? 0x070a : 0x068a;
            r.checkpoint.ax = pos == 0x140c ? plan.calls[1].argument : plan.calls[3].argument;
            r.accepted = true; r.error.clear(); return out;
        } catch (const std::exception& e) { r.error = e.what(); return out; }
    }
    if (prior.next_instruction != 0x8497 || prior.next_target != 0x070a
        || prior.ax != plan.calls[1].argument || byte(0x05c8) != 1
        || memory.read_dos_owned_byte(eg6, 0x20) != 24
        || memory.read_dos_owned_byte(eg6, 0x21) != 0x32
        || memory.read_dos_owned_byte(eg6, 0x688) != 0x28
        || memory.read_dos_owned_byte(eg6, 0x689) != 0x06) return out;
    const auto draw = draw_millennium_dos_analysis_digit(game, driver, memory, vga,
        prior.game_segment, eg6, static_cast<std::uint8_t>('0' + plan.calls[1].argument));
    if (!draw.accepted) { r.error = draw.error; return out; }
    r.effects = draw.effects; out.ports = draw.ports;
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x06db, MemoryTransferElementWidth::byte, 0);
    put(0x7c13, MemoryTransferElementWidth::word, 0x150c);
    r.checkpoint = prior; r.checkpoint.next_instruction = 0x84a2; r.checkpoint.next_target = 0x05f1;
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
