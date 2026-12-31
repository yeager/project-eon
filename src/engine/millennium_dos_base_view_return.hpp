#pragma once

#include "engine/millennium_dos_base_empty_slot_render.hpp"

namespace eon {

// $85a5 restores the loop count, advances the four-byte slot and
// either returns to $855f or calls the cursor-hide service at $85ab.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_base_empty_slot_loop(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base slot loop requires the owned vacant-slot return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x85a5 || prior.next_target || prior.ax != 0xb9
        || !prior.remaining || prior.remaining > 8 || prior.dx != 0xb1U - prior.remaining
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    for (unsigned i = 0; i < 0x1a; ++i)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x85a5U + i))
            != game[0x84a5U + i]) return out;
    const unsigned slot = 8U - prior.remaining;
    if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x1356U + 4U * slot)) != 0
        || memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x1357U + 4U * slot)) != 0
        || memory.read_dos_owned_byte(cs, 0x05c8) != 1) return out;
    out.checkpoint = prior;
    --out.checkpoint.remaining;
    if (out.checkpoint.remaining) {
        out.checkpoint.ax = static_cast<std::uint16_t>(0xa9U + slot);
        out.checkpoint.next_instruction = 0x8562; out.checkpoint.next_target = 0x068a;
    } else {
        out.checkpoint.next_instruction = 0x85ab; out.checkpoint.next_target = 0x0bd7;
    }
    out.accepted = true; out.error.clear(); return out;
}

// The cursor is hidden on entry. $85ae writes the shared $7c12 stream,
// which positions the text cursor and changes the foreground without
// drawing a glyph. $85c9 then waits for input release.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_base_view_release(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base view release requires the owned completed slot loop";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x85ab || prior.next_target != 0x0bd7
        || prior.remaining || prior.dx != 0xb0 || prior.ax != 0xb9 || !driver_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) { return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at)); };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x85abU, 0x29U}, {0x0bd7U, 8U}, {0x0b76U, 0x27U},
             {0x05f1U, 0x61U}, {0x073cU, 0x42U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (byte(cs, 0x07d8) != 0 || byte(cs, 0x05c8) != 1 || word(cs, 0x0107) != 0xa000
        || byte(cs, 0x7c12) != 0x16 || byte(cs, 0x7c15) != 0x10 || byte(cs, 0x7c17) != 0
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
        out.effects = {"millennium-base-view-release-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        put(cs, 0x7c13, W::word, 0x061e); put(cs, 0x7c16, W::byte, 0x0c);
        put(cs, 0x011e, W::byte, 0x0c); put(cs, 0x05ca, W::word, 0x7c18); put(cs, 0x05cc, W::word, cs);
        for (const auto* call : {&positioned, &colored})
            for (const auto& w : call->writes) put(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
        out.checkpoint = prior; out.checkpoint.next_instruction = 0x85c9; out.checkpoint.next_target = 0x0b76;
        out.checkpoint.ax = 3; out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

// $85c9 polls both buttons. On release $85cc clears the hover action
// and $85d1 tail-jumps to the cursor-show service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult wait_millennium_dos_base_view_release(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base view release lacks owned input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x85c9 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x85c9U, 0x0bU}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}, {0x76e9U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x07d8) != 0 || byte(0x75a9) != 0xa7 || byte(0x07d9) != 1) return out;
    const auto keyboard=byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held;
    if (*keyboard) {
        const auto first=byte(0x2f23), last=byte(0x2f36);
        if (!first || !last) return out;
        held=*first || *last;
    } else {
        if (!mouse || mouse->buttons > 3) return out;
        held=mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (!held) {
        out.effects = {"millennium-base-view-clear-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75a9}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
        out.checkpoint.next_instruction = 0x85d1; out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true; out.error.clear(); return out;
}

// After the cursor service has shown the cursor, the dispatcher returns
// to $76e9, where the normal map release/show sequence resumes.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_base_view_cursor(std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x85d1 || prior.next_target != 0x0bdf
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 1
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a9) != 0
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    auto next = prior; next.next_instruction = 0x76e9; next.next_target = 0x0b76;
    return next;
}

} // namespace eon
