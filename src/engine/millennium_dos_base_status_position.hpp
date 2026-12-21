#pragma once

#include "engine/millennium_dos_base_status_entry.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"

namespace eon {

// $85e8 sets the position and foreground in $7c12, then calls $05f7.
// The template ends without a glyph. Stop at $85f9 before the separate
// $a248 status drawing call. Only the admitted EGA text driver is supported.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_base_status_position(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base status position requires the owned EGA icon return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x85d4
        || prior.next_instruction != 0x85e8 || prior.next_target || prior.ax != 0x72
        || prior.remaining || prior.stream_call_depth || !driver_segment || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x85e8U, 0x11U}, {0x05f1U, 0x61U},
             {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, 0x75a6) != 0x30cf || byte(cs, 0x75a8) != 3 || byte(cs, 0x07d8) != 0
        || word(cs, 0x0107) != 0xa000 || byte(cs, 0x7c12) != 0x16
        || byte(cs, 0x7c15) != 0x10 || byte(cs, 0x7c17) != 0
        || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment) return out;
    for (unsigned i = 0; i < 31; ++i) if (byte(driver_segment, i) != driver[i]) return out;
    const auto cursor = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
    if (!cursor || !page) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto pos = session.profile().handler_offsets[3], fg = session.profile().handler_offsets[4];
        for (const auto handler : {pos, fg})
            for (unsigned i = 0; i < 17; ++i) if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        const auto positioned = session.observe_call({1, driver_segment, pos, 3, 0, 3900, *page});
        const auto colored = session.observe_call({2, driver_segment, fg, 4, 0x0c, 0, 3900, *page});
        out.effects = {"millennium-base-status-position-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        put(cs, 0x7c13, W::word, 0x061e); put(cs, 0x7c16, W::byte, 0x0c);
        put(cs, 0x011e, W::byte, 0x0c); put(cs, 0x05ca, W::word, 0x7c18); put(cs, 0x05cc, W::word, cs);
        for (const auto* call : {&positioned, &colored})
            for (const auto& w : call->writes) put(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
        out.checkpoint = prior; out.checkpoint.next_instruction = 0x85f9;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

} // namespace eon
