#pragma once

#include "engine/millennium_dos_f5_inner_rectangle.hpp"
#include "engine/millennium_dos_f4_selected_text.hpp"
#include "game_text_localization.hpp"

namespace eon {

struct MillenniumDosF5InnerTextLine {
    bool accepted = false;
    std::string error;
    AdmittedGameText text;
    std::uint16_t bank = 0, offset = 0, position = 0;
    std::uint8_t foreground = 0, background = 0;
    bool heading = false;
};

// $becd selects $160. After that stream, $bed3 positions the first
// dynamic line at $0602 and $bee7 reads its pointer from $da3d. Further
// lines require a separate $bce0 lookup and a NUL-terminated pointer loop.
[[nodiscard]] inline MillenniumDosF5InnerTextLine plan_millennium_dos_f5_inner_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    std::span<const AdmittedGameText> admitted, bool heading) {
    MillenniumDosF5InnerTextLine out;
    out.error = "Inner bulletin text requires owned $becd/$bed8 source and a localized plain stream";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || !sequence.map_function_five
        || sequence.next_instruction != (heading ? 0xbecd : 0xbee7)
        || sequence.next_target != (heading ? 0x0682 : 0x05e1)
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
    const auto cs = sequence.game_segment;
    for (const auto& [start, count] : {std::pair{0xbecdU, 0x2dU}, {0x0682U, 0x24U},
             {0x05e1U, 0x16U}, {0x0741U, 0x3dU}, {0x077eU, 0x3fU}, {0x0131U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto segment = word(cs, 0x0116);
    if (!segment || !*segment || byte(cs, 0xda05) != 4) return out;
    const auto offset = heading ? word(*segment, 0x02c0) : word(cs, 0xda3d);
    if (!offset) return out;
    if (heading) {
        if (*offset != 0x1dc2) return out;
        for (unsigned i = 0; i < 7; ++i)
            if (byte(*segment, *offset + i) != bank[*offset + i]) return out;
        // The trailing foreground reset consumes a zero operand before the terminator.
        if (byte(*segment, 0x1dda) != 0x10 || byte(*segment, 0x1ddb) != 0
            || byte(*segment, 0x1ddc) != 0) return out;
    } else if (byte(cs, 0x05c8) != 0xff) return out;
    const unsigned text_offset = *offset + (heading ? 7U : 0U);
    const auto it = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
        return t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
            && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_offset == text_offset && t.source_size == t.original_text.size()
            && t.source_size > 0 && t.source_size <= 32
            && (!heading || (t.id == "millennium.dos.f5.special-bulletin" && t.source_size == 17));
    });
    if (it == admitted.end()) return out;
    for (unsigned i = 0; i < it->source_size; ++i) {
        const auto c = static_cast<std::uint8_t>(it->original_text[i]);
        if (c < 0x20 || c >= 0x7f || text_offset + i >= bank.size() || bank[text_offset + i] != c
            || byte(*segment, text_offset + i) != c) return out;
    }
    if (!heading && byte(*segment, text_offset + static_cast<unsigned>(it->source_size)) != 0) return out;
    out.text = *it; out.bank = *segment; out.offset = static_cast<std::uint16_t>(text_offset);
    out.position = heading ? 0x0502 : 0x0602;
    // The title sets foreground 1/background 15 and resets foreground to 0.
    out.foreground = heading ? 1 : 0; out.background = 15; out.heading = heading;
    out.accepted = true; out.error.clear(); return out;
}

// $077e's $ff mode requests a sound and two video function-$13 calls
// before the ordinary opaque INT 93h glyph. Only the sound-disabled branch
// and the hash-bound EGA driver's no-op video function are admitted here.
struct MillenniumDosF5InnerGlyph {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
    std::uint16_t next_glyph = 0;
};

// For the heading this executes the initial $16/$10/$11 controls.
// For the dynamic line $bed8 must already have positioned the driver.
[[nodiscard]] inline MillenniumDosF5InnerGlyph prepare_millennium_dos_f5_inner_line(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> text_driver, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const AdmittedGameText> admitted,
    std::uint16_t text_segment, bool heading) {
    MillenniumDosF5InnerGlyph out;
    out.error = "Inner bulletin line requires owned source controls and EGA text driver";
    const auto line = plan_millennium_dos_f5_inner_text(game, bank, sequence, memory, admitted, heading);
    if (!line.accepted || !text_segment || text_driver.size() != 2040
        || to_hex(sha256(text_driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    if (byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != static_cast<std::uint8_t>(text_segment)
        || byte(0, 0x024f) != static_cast<std::uint8_t>(text_segment >> 8U)) return out;
    for (unsigned i = 0; i < 31; ++i) if (byte(text_segment, i) != text_driver[i]) return out;
    try {
        MillenniumDosInt93TextSession session(text_driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text_driver)), text_segment, text_segment, 0});
        const auto cursor = static_cast<std::uint16_t>((line.position >> 8U) * 640U + (line.position & 0xffU) * 2U);
        for (const unsigned f : {3U, 4U, 5U}) {
            const auto h = session.profile().handler_offsets[f];
            if (h + 17U > text_driver.size()) return out;
            for (unsigned i = 0; i < 17; ++i) if (byte(text_segment, h + i) != text_driver[h + i]) return out;
        }
        if (!heading && (byte(text_segment, 0x20) != static_cast<std::uint8_t>(cursor)
            || byte(text_segment, 0x21) != static_cast<std::uint8_t>(cursor >> 8U)
            || byte(text_segment, 0x688) != 8 || byte(text_segment, 0x689) != 6
            || byte(text_segment, 0x68a) != 0x80 || byte(text_segment, 0x68b) != 6)) return out;
        out.effects = {"millennium-f5-inner-line-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        put(sequence.game_segment, 0x05c8, W::byte, 0xff);
        if (heading) {
            for (const auto& [function, value] : {std::pair{3U, static_cast<unsigned>(cursor)}, {4U, 1U}, {5U, 15U}}) {
                const auto call = session.observe_call({function - 2U, text_segment,
                    session.profile().handler_offsets[function], static_cast<std::uint8_t>(function),
                    static_cast<std::uint8_t>(value), static_cast<std::uint16_t>(value)});
                if (function >= 4) put(sequence.game_segment, static_cast<std::uint16_t>(0x011eU + function - 4U),
                    W::byte, static_cast<std::uint16_t>(value));
                for (const auto& w : call.writes) put(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
            }
        }
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.effects = {}; out.error = e.what(); return out; }
}

[[nodiscard]] inline MillenniumDosF5InnerGlyph draw_millennium_dos_f5_inner_glyph(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> text_driver, std::span<const std::uint8_t> video_driver,
    const MillenniumDosPostGxSequenceCheckpoint& sequence, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosF5InnerTextLine& line,
    std::uint16_t text_segment, std::uint16_t video_segment, unsigned glyph) {
    MillenniumDosF5InnerGlyph out;
    out.error = "Inner bulletin glyph requires owned $ff text, silent sound and EGA drivers";
    if (!line.accepted || !sequence.generation || !sequence.eon_owned || sequence.original_execution_observed
        || !sequence.map_function_five || !sequence.map_navigation || !text_segment || !video_segment
        || glyph >= line.text.source_size || line.text.source_size > 32
        || line.text.original_text.size() != line.text.source_size
        || line.text.source_language != "en" || line.text.source_leaf != "2200AD4.BIN"
        || line.text.source_sha256 != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || line.offset != line.text.source_offset || line.offset + line.text.source_size >= bank.size()
        || line.position != (line.heading ? 0x0502 : 0x0602)
        || line.foreground != (line.heading ? 1 : 0) || line.background != 15
        || (line.heading && (line.offset != 0x1dc9 || line.text.id != "millennium.dos.f5.special-bulletin"))
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || text_driver.size() != 2040 || to_hex(sha256(text_driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video_driver.size() != 4632 || to_hex(sha256(video_driver)) != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || vga.generation != sequence.generation || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e) return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> bytes) {
        for (unsigned i = 0; i < bytes.size(); ++i) if (byte(seg, at + i) != bytes[i]) return false;
        return true;
    };
    const auto cs = sequence.game_segment;
    if (byte(cs, 0x05c8) != 0xff || !byte(cs, 0x0121).value_or(0)
        || word(cs, 0x0116) != line.bank || (!line.heading && word(cs, 0xda3d) != line.offset)
        || word(0, 0x024c) != 0 || word(0, 0x024e) != text_segment
        || word(0, 0x0244) != 0 || word(0, 0x0246) != video_segment) return out;
    for (const auto& [start, count] : {std::pair{0x077eU, 0x3fU}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        if (!matches(cs, start, game.subspan(start - 0x100U, count))) return out;
    if (!matches(text_segment, 0, text_driver.first(31))
        || !matches(text_segment, 0x27, text_driver.subspan(0x27, 20))
        || !matches(video_segment, 0, video_driver.first(0x40))
        || !matches(video_segment, 0x52, video_driver.subspan(0x52, 2))
        || video_driver[0x52] != 0x34 || video_driver[0x53] != 0x02
        || !matches(video_segment, 0x234, video_driver.subspan(0x234, 1)) || video_driver[0x234] != 0xc3)
        return out;
    const auto ch = static_cast<std::uint8_t>(line.text.original_text[glyph]);
    if (ch < 0x20 || ch >= 0x7f || bank[line.offset + glyph] != ch
        || byte(line.bank, line.offset + glyph) != ch) return out;
    const auto cursor = word(text_segment, 0x20), fg = word(text_segment, 0x688), bg = word(text_segment, 0x68a);
    const unsigned expected = (line.position >> 8U) * 640U + (line.position & 0xffU) * 2U + glyph * 2U;
    if (!cursor || *cursor != expected || fg != 0x0608U + line.foreground * 8U
        || bg != 0x0608U + line.background * 8U) return out;
    try {
        MillenniumDosInt93TextSession session(text_driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text_driver)), text_segment, text_segment, 0});
        const auto handler = session.profile().handler_offsets[1];
        if (handler + 17U > text_driver.size() || !matches(text_segment, handler, text_driver.subspan(handler, 17))) return out;
        MillenniumDosInt93EgaDrawObservation draw;
        draw.sequence = 1; draw.handler_segment = text_segment; draw.handler_offset = handler;
        draw.ah = 1; draw.al = ch; draw.cursor_word = *cursor;
        for (unsigned p = 0; p < 4; ++p) {
            const auto f = word(text_segment, *fg + p * 2U), b = word(text_segment, *bg + p * 2U);
            if (!f || !b) return out;
            draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
        }
        const auto rendered = session.observe_ega_draw(draw);
        out.effects = {"millennium-f5-inner-glyph-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        // $d0c9 receives AX=$0003. AH=0 skips its $d0c7 store;
        // the owned sound-disabled branch returns without further effects.
        for (const auto& w : rendered.driver_writes)
            put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, w.value);
        for (const auto& w : rendered.plane_writes)
            put({NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset}, MemoryTransferElementWidth::word, w.value);
        out.ports = rendered.port_writes;
        out.next_glyph = static_cast<std::uint16_t>(glyph + 1U);
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.effects = {}; out.error = e.what(); return out; }
}

struct MillenniumDosF5InnerLineReturn {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0;
};

// Finish the heading's $10/$00 control and NUL, or the first plain
// dynamic stream's NUL. The caller retains the original entry checkpoint
// while drawing and must commit these effects before advancing the caller.
[[nodiscard]] inline MillenniumDosF5InnerLineReturn finish_millennium_dos_f5_inner_line(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, std::span<const AdmittedGameText> admitted,
    const MillenniumDosF5InnerTextLine& line, std::uint16_t driver_segment, unsigned glyphs) {
    MillenniumDosF5InnerLineReturn out;
    out.error = "Inner bulletin return requires the completed owned text stream";
    const auto plan = plan_millennium_dos_f5_inner_text(game, bank, sequence, memory, admitted, line.heading);
    if (!plan.accepted || !line.accepted || plan.bank != line.bank || plan.offset != line.offset
        || plan.position != line.position || plan.text.id != line.text.id
        || plan.text.original_text != line.text.original_text || glyphs != plan.text.source_size
        || !driver_segment || driver.size() != 2040
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cursor = (plan.position >> 8U) * 640U + (plan.position & 0xffU) * 2U + glyphs * 2U;
    if (word(0, 0x024c) != 0 || word(0, 0x024e) != driver_segment
        || byte(sequence.game_segment, 0x05c8) != 0xff
        || word(driver_segment, 0x20) != cursor
        || word(driver_segment, 0x688) != 0x0608U + plan.foreground * 8U
        || word(driver_segment, 0x68a) != 0x0608U + plan.background * 8U) return out;
    for (unsigned i = 0; i < 31; ++i) if (byte(driver_segment, i) != driver[i]) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        out.effects = {"millennium-f5-inner-return-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        if (line.heading) {
            const auto handler = session.profile().handler_offsets[4];
            if (handler + 17U > driver.size()) { out.effects = {}; return out; }
            for (unsigned i = 0; i < 17; ++i)
                if (byte(driver_segment, handler + i) != driver[handler + i]) { out.effects = {}; return out; }
            const auto call = session.observe_call({1, driver_segment, handler, 4, 0, 0, 0});
            put(sequence.game_segment, 0x011e, W::byte, 0);
            for (const auto& w : call.writes) put(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
        }
        put(sequence.game_segment, 0x05ca, W::word, static_cast<std::uint16_t>(line.offset + glyphs + (line.heading ? 3U : 1U)));
        put(sequence.game_segment, 0x05cc, W::word, line.bank);
        out.next_instruction = line.heading ? 0xbed3 : 0xbeea;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.effects = {}; out.error = e.what(); return out; }
}

struct MillenniumDosF5InnerTextTransition {
    MillenniumDosPostGxSequenceResult step;
    std::uint16_t stream_index = 0, stream_offset = 0;
};

// $bed3 positions the first dynamic line, then $bee7 enters $05e1
// with AX and SI loaded from $da3f/$da3d. No stream is inferred here.
[[nodiscard]] inline MillenniumDosF5InnerTextTransition
position_millennium_dos_f5_inner_dynamic(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment) {
    MillenniumDosF5InnerTextTransition out;
    auto& r = out.step;
    r.error = "Inner bulletin positioning requires the owned $bed3 return";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_function_five
        || prior.next_instruction != 0xbed3 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x17U; ++i)
        if (byte(prior.game_segment, 0xbed3U + i) != game[0xbdd3U + i]) return out;
    const auto ax = word(prior.game_segment, 0xda3f), si = word(prior.game_segment, 0xda3d);
    const auto bank = word(prior.game_segment, 0x0116);
    if (!ax || !si || !bank || !*bank || !byte(*bank, *si)
        || byte(prior.game_segment, 0x05c8) != 0xff) return out;
    const auto position = position_millennium_dos_f4_selected_text(game, driver, memory,
        prior.game_segment, driver_segment, 0x0602, false, false, false, true);
    if (!position.accepted) { r.error = position.error; return out; }
    r.effects = position.effects; r.checkpoint = prior;
    r.checkpoint.ax = *ax; r.checkpoint.si = *si; r.checkpoint.dx = 0x0602;
    r.checkpoint.helper_segment = *bank; r.checkpoint.helper_offset = *si;
    r.checkpoint.next_instruction = 0xbee7; r.checkpoint.next_target = 0x05e1;
    r.accepted = true; r.error.clear(); return out;
}

// $beec pops the selector saved by $beaf. $bce0 resolves the next
// bank table entry. The resulting stream may contain controls or unadmitted
// text and is deliberately left at the $befa inspection boundary.
[[nodiscard]] inline MillenniumDosF5InnerTextTransition
resolve_millennium_dos_f5_inner_next_stream(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::uint8_t saved_selector) {
    MillenniumDosF5InnerTextTransition out;
    auto& r = out.step;
    r.error = "Inner bulletin stream lookup requires the owned $beea return and saved selector";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_function_five || saved_selector >= 0x80
        || prior.next_instruction != 0xbeea || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbeeaU, 0x24U}, {0xbce0U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    const auto data = word(prior.game_segment, 0x0116);
    if (!data || !*data || byte(prior.game_segment, 0xda42) != static_cast<std::uint8_t>(saved_selector | 0x80U))
        return out;
    const auto index = static_cast<std::uint16_t>(0x160U + saved_selector);
    const unsigned entry = index * 2U;
    if (entry + 1U >= bank.size()) return out;
    const auto offset = word(*data, entry);
    const auto expected = static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U));
    if (!offset || *offset != expected || *offset >= bank.size() || byte(*data, *offset) != bank[*offset]) return out;
    out.stream_index = index; out.stream_offset = *offset;
    r.checkpoint = prior; r.checkpoint.ax = 2; r.checkpoint.si = *offset;
    r.checkpoint.helper_segment = *data; r.checkpoint.helper_offset = *offset;
    r.checkpoint.next_instruction = 0xbefa; r.checkpoint.next_target = 0;
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
