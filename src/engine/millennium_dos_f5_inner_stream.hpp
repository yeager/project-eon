#pragma once

#include "engine/millennium_dos_f5_inner_text.hpp"

namespace eon {

struct MillenniumDosF5InnerStreamStep {
    MillenniumDosPostGxSequenceResult step;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
    std::optional<AdmittedGameText> text;
    std::uint16_t glyph = 0;
    bool complete = false;
};

// $bf16 calls $0682 with index $15e after the input release. This
// prompt is a single stream, so its NUL returns to $bf19 rather than $bf03.
[[nodiscard]] inline MillenniumDosF5InnerStreamStep begin_millennium_dos_f5_inner_prompt(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosF5InnerStreamStep out;
    auto& r = out.step;
    r.error = "Inner bulletin prompt requires the owned $bf16 call and $15e source";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_function_five || prior.next_instruction != 0xbf16
        || prior.next_target != 0x0682 || prior.ax != 0x015e
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbf13U, 9U}, {0x0682U, 0x24U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    const auto data = word(prior.game_segment, 0x0116);
    if (!data || !*data || word(*data, 0x02bc) != 0x1d88 || byte(*data, 0x1d88) != bank[0x1d88]) return out;
    r.effects = {"millennium-f5-inner-prompt-" + std::to_string(memory.revision()), true, {{
        1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xff}}};
    r.checkpoint = prior; r.checkpoint.helper_segment = *data;
    r.checkpoint.si = r.checkpoint.helper_offset = 0x1d88;
    r.checkpoint.next_instruction = 0x05f8; r.checkpoint.next_target = 0;
    r.accepted = true; r.error.clear(); return out;
}

// $befa tests the current byte, $bf00 calls $05e1, and $bf03
// advances the row before $bf0a returns to $befa. SI continues after
// each NUL. The table lookup occurs only once, before this loop.
[[nodiscard]] inline MillenniumDosF5InnerStreamStep begin_millennium_dos_f5_inner_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::uint16_t index) {
    MillenniumDosF5InnerStreamStep out;
    auto& r = out.step;
    r.error = "Inner bulletin requires the owned $befa stream";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_function_five || prior.next_instruction != 0xbefa
        || prior.next_target || index < 0x160 || index > 0x1df
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x14U; ++i)
        if (byte(prior.game_segment, 0xbefaU + i) != game[0xbdfaU + i]) return out;
    const auto data = word(prior.game_segment, 0x0116);
    if (!data || !*data || prior.helper_segment != *data || prior.si != prior.helper_offset
        || prior.si >= bank.size() || byte(*data, prior.si) != bank[prior.si]) return out;
    const unsigned entry = index * 2U;
    const auto start = static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U));
    const auto saved_end = word(prior.game_segment, 0x05ca);
    const auto saved_seg = word(prior.game_segment, 0x05cc);
    if (word(*data, entry) != start || prior.si < start || static_cast<unsigned>(prior.si - start) > 4096U
        || (prior.si != start && (saved_end != prior.si || saved_seg != *data))) return out;
    r.checkpoint = prior;
    if (!bank[prior.si]) {
        r.checkpoint.next_instruction = 0xbf0e; r.checkpoint.next_target = 0x0b76;
        out.complete = true;
    } else {
        r.effects = {"millennium-f5-stream-begin-" + std::to_string(memory.revision()), true, {{
            1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xff}}};
        r.checkpoint.next_instruction = 0x05f8; r.checkpoint.next_target = 0;
    }
    r.accepted = true; r.error.clear(); return out;
}

// One operation of the owned $05e1/$05f7 stream. Nested substitutions and
// repeats remain explicit boundaries. Visible characters require admission.
[[nodiscard]] inline MillenniumDosF5InnerStreamStep step_millennium_dos_f5_inner_stream(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, std::span<const std::uint8_t> video,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    std::uint16_t video_segment, std::uint16_t index, std::span<const AdmittedGameText> admitted) {
    MillenniumDosF5InnerStreamStep out;
    auto& r = out.step;
    r.error = "Inner bulletin operation requires owned $05e1, EGA and localized source";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_function_five || prior.next_instruction != 0x05f8
        || prior.next_target || !driver_segment || !video_segment || !prior.helper_segment
        || prior.si != prior.helper_offset || prior.si >= bank.size() || index < 0x15e || index > 0x1df || index == 0x15f
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video.size() != 4632 || to_hex(sha256(video)) != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || vga.generation != prior.generation || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> data) {
        for (unsigned i = 0; i < data.size(); ++i) if (byte(seg, at + i) != data[i]) return false;
        return true;
    };
    const auto cs = prior.game_segment, bs = prior.helper_segment;
    const unsigned entry = static_cast<unsigned>(index) * 2U;
    const auto start = static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U));
    if (word(bs, entry) != start || prior.si < start || static_cast<unsigned>(prior.si - start) > 4096U)
        return out;
    unsigned scan = start;
    while (scan < prior.si) {
        const auto c = bank[scan];
        if (!c && (scan + 1U >= bank.size() || !bank[scan + 1U])) return out;
        if (c == 0x12 || c == 0x1a || (c < 0x20 && c != 0 && c != 0x10 && c != 0x11 && c != 0x16))
            return out;
        scan += c == 0x10 || c == 0x11 ? 2U : c == 0x16 ? 3U : 1U;
    }
    if (scan != prior.si) return out;
    if (word(cs, 0x0116) != bs || byte(cs, 0x05c8) != 0xff || !byte(cs, 0x0121).value_or(0)
        || byte(cs, 0xda05) != 4 || word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
        || word(0, 0x0244) != 0 || word(0, 0x0246) != video_segment
        || !matches(cs, 0x05e1, game.subspan(0x4e1, 0x30))
        || !matches(cs, 0x077e, game.subspan(0x67e, 0x3f))
        || !matches(cs, 0xd0c9, game.subspan(0xcfc9, 0x3b))
        || !matches(cs, 0x0124, game.subspan(0x24, 13))
        || !matches(driver_segment, 0, driver.first(31))
        || !matches(video_segment, 0, video.first(0x40))
        || !matches(video_segment, 0x52, video.subspan(0x52, 2)) || word(video_segment, 0x52) != 0x234
        || !matches(video_segment, 0x234, video.subspan(0x234, 1)) || video[0x234] != 0xc3
        || byte(bs, prior.si) != bank[prior.si]) return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto op = bank[prior.si];
    r.effects = {"millennium-f5-stream-op-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        r.effects.effects.push_back({r.effects.effects.size() + 1U, at, width, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, value);
    };
    using W = MemoryTransferElementWidth;
    r.checkpoint = prior;
    if (!op) {
        dos(cs, 0x05ca, W::word, static_cast<std::uint16_t>(prior.si + 1U));
        dos(cs, 0x05cc, W::word, bs);
        r.checkpoint.si = static_cast<std::uint16_t>(prior.si + 1U);
        r.checkpoint.helper_offset = r.checkpoint.si;
        r.checkpoint.next_instruction = index == 0x15e ? 0xbf19 : 0xbf03;
        r.checkpoint.next_target = index == 0x15e ? 0x0f05 : 0;
        if (index == 0x15e) r.checkpoint.ax = 0x15e;
        out.complete = true;
    } else {
        try {
            MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
            const auto cursor = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
            const auto fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
            if (!cursor || !fg || !bg || !page) { r.effects = {}; return out; }
            const auto handler_matches = [&](unsigned f) {
                const auto h = session.profile().handler_offsets[f];
                return h + 17U <= driver.size() && matches(driver_segment, h, driver.subspan(h, 17));
            };
            const auto write_call = [&](const auto& call) {
                for (const auto& w : call.writes) dos(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
            };
            unsigned advance = 1;
            if (op == 0x10 || op == 0x11) {
                const unsigned f = op == 0x10 ? 4U : 5U;
                if (prior.si + 1U >= bank.size() || byte(bs, prior.si + 1U) != bank[prior.si + 1U]
                    || bank[prior.si + 1U] > 15 || !handler_matches(f)) { r.effects = {}; return out; }
                const auto color = bank[prior.si + 1U];
                if (!matches(cs, f == 4 ? 0x06c3 : 0x06cf, game.subspan(f == 4 ? 0x5c3 : 0x5cf, 12))) { r.effects = {}; return out; }
                dos(cs, f == 4 ? 0x011e : 0x011f, W::byte, color);
                write_call(session.observe_call({1, driver_segment, session.profile().handler_offsets[f],
                    static_cast<std::uint8_t>(f), color, 0}));
                advance = 2;
            } else if (op == 0x16) {
                if (prior.si + 2U >= bank.size() || !matches(bs, prior.si + 1U, bank.subspan(prior.si + 1U, 2))) {
                    r.effects = {}; return out;
                }
                const auto pos = static_cast<std::uint16_t>(bank[prior.si + 1U] | (static_cast<unsigned>(bank[prior.si + 2U]) << 8U));
                const auto step = position_millennium_dos_f4_selected_text(game, driver, memory, cs, driver_segment, pos, false, false, false, true);
                if (!step.accepted) { r.effects = {}; return out; }
                r.effects = step.effects; advance = 3;
            } else {
                if (op < 0x20 || op >= 0x7f || *cursor > 15438 || !handler_matches(1)
                    || *fg < 0x608 || *fg > 0x680 || (*fg - 0x608U) % 8U
                    || *bg < 0x608 || *bg > 0x680 || (*bg - 0x608U) % 8U) { r.effects = {}; return out; }
                const auto it = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
                    return t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                        && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                        && t.source_size == t.original_text.size() && t.source_size && t.source_size <= 64
                        && t.source_offset <= prior.si && prior.si - t.source_offset < t.source_size;
                });
                if (it == admitted.end() || it->source_offset + it->source_size >= bank.size()
                    || !matches(bs, static_cast<unsigned>(it->source_offset), bank.subspan(it->source_offset, it->source_size))) {
                    r.effects = {}; return out;
                }
                for (unsigned i = 0; i < it->source_size; ++i)
                    if (bank[it->source_offset + i] != static_cast<std::uint8_t>(it->original_text[i])) { r.effects = {}; return out; }
                const unsigned glyph_offset = 0x58U + (op - 0x20U) * 16U;
                if (glyph_offset + 16U > driver.size() || !matches(driver_segment, glyph_offset, driver.subspan(glyph_offset, 16))
                    || !matches(driver_segment, *fg, driver.subspan(*fg, 8))
                    || !matches(driver_segment, *bg, driver.subspan(*bg, 8))) { r.effects = {}; return out; }
                out.text = *it; out.glyph = static_cast<std::uint16_t>(prior.si - it->source_offset);
                MillenniumDosInt93EgaDrawObservation draw;
                draw.sequence = 1; draw.handler_segment = driver_segment;
                draw.handler_offset = session.profile().handler_offsets[1]; draw.ah = 1; draw.al = op; draw.cursor_word = *cursor;
                for (unsigned p = 0; p < 4; ++p) {
                    const auto f = word(driver_segment, *fg + p * 2U), b = word(driver_segment, *bg + p * 2U);
                    if (!f || !b) { r.effects = {}; return out; }
                    draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
                }
                const auto rendered = session.observe_ega_draw(draw);
                for (const auto& w : rendered.driver_writes) dos(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
                for (const auto& w : rendered.plane_writes) put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset}, W::word, w.value);
                out.ports = rendered.port_writes;
            }
            r.checkpoint.si = static_cast<std::uint16_t>(prior.si + advance);
            r.checkpoint.helper_offset = r.checkpoint.si;
        } catch (const std::exception& e) { r.effects = {}; out.ports.clear(); r.error = e.what(); return out; }
    }
    r.accepted = true; r.error.clear(); return out;
}

// $bf03 increments DH; $bf07 preserves DX through $073c.
[[nodiscard]] inline MillenniumDosF5InnerTextTransition advance_millennium_dos_f5_inner_row(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver, std::uint16_t driver_segment) {
    MillenniumDosF5InnerTextTransition out;
    auto& r = out.step;
    r.error = "Inner bulletin row requires the owned $bf03 return";
    if (prior.next_instruction != 0xbf03 || prior.next_target || !prior.map_function_five
        || !prior.map_navigation || !prior.eon_owned || prior.original_execution_observed
        || !prior.generation || !prior.helper_segment || (prior.dx >> 8U) >= 24U
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 0x0aU; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0xbf03U + i))
            != game[0xbe03U + i]) return out;
    const auto pos = static_cast<std::uint16_t>(prior.dx + 0x100U);
    const auto positioned = position_millennium_dos_f4_selected_text(game, driver, memory,
        prior.game_segment, driver_segment, pos, false, false, false, true);
    if (!positioned.accepted) { r.error = positioned.error; return out; }
    r.effects = positioned.effects; r.checkpoint = prior; r.checkpoint.dx = pos;
    r.checkpoint.next_instruction = 0xbefa; r.checkpoint.next_target = 0;
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
