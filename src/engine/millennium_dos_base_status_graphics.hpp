#pragma once

#include "engine/millennium_dos_base_status_position.hpp"
#include "engine/millennium_dos_research_presentation.hpp"

namespace eon {

struct MillenniumDosBaseStatusGraphics {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::optional<MillenniumDosF4LabelPresentation> presentation;
};

// $a248 calls $0666 with index $c8. Execute that complete EGA stream
// before returning to $a265. The following colour, position and numbers
// remain separate source calls and are not inferred here.
[[nodiscard]] inline MillenniumDosBaseStatusGraphics render_millennium_dos_base_status_heading(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted) {
    MillenniumDosBaseStatusGraphics out;
    out.error = "Base status heading requires the owned EGA position return";
    const bool active = prior.status_update_dispatch && prior.next_instruction == 0xa35b
        && prior.next_target == 0xa248;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || (!active && (!prior.map_navigation || prior.cx != 0x85d4 || prior.next_instruction != 0x85f9
            || prior.next_target || prior.ax != 0x72)) || prior.remaining || prior.stream_call_depth
        || !driver_segment || game.size() != 54391 || bank.size() != 12494 || driver.size() != 2040
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{active ? 0xa358U : 0x85f9U, active ? 3U : 0x0aU}, {0xa248U, 0x1dU},
             {0x0666U, 28U}, {0x05f7U, 27U}, {0x073cU, 0x42U}, {0x06cfU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto segment = word(cs, 0x0116), record = word(cs, 0xda20);
    if (!segment || !*segment || !record || *record > 0xffe5U || !byte(cs, *record + 0x1aU)
        || (!active && (word(cs, 0x75a6) != 0x30cf || byte(cs, 0x75a8) != 3))
        || byte(cs, 0x07d8) != 0
        || word(cs, 0x0107) != 0xa000 || word(*segment, 0x190) != 0x0c98
        || (bank[0x190] | (static_cast<unsigned>(bank[0x191]) << 8U)) != 0x0c98) return out;
    for (unsigned i = 0; i < 21; ++i) if (byte(*segment, 0x0c98U + i) != bank[0x0c98U + i]) return out;
    const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
        return t.id == "millennium.dos.base-status.tracking" && t.source_language == "en"
            && t.source_leaf == "2200AD4.BIN" && t.source_sha256
                == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_offset == 0x0c9f && t.source_size == 9 && t.original_text == "TRACKING:";
    });
    if (token == admitted.end()) { out.error = "Base status heading lacks admitted text"; return out; }
    const auto definitions = game_text_definitions();
    const auto definition = std::ranges::find_if(definitions, [&](const GameTextDefinition& d) {
        return d.game == Game::millennium && d.platform == Platform::dos && d.id == token->id
            && d.source_leaf == token->source_leaf && d.source_sha256 == token->source_sha256
            && d.source_language == token->source_language && d.source_offset == token->source_offset
            && d.source_size == token->source_size && d.original_text == token->original_text
            && d.canonical_english == token->canonical_english;
    });
    if (definition == definitions.end()) return out;
    auto memory = initial;
    auto vga = initial_vga;
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"base-status-heading-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width, NativeRuntimeByteOrder::little_endian, value}}};
        return memory.apply(effects).accepted;
    };
    using W = MemoryTransferElementWidth;
    if (!put(0x05c8, W::byte, 0)) return out; // $066e
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7; stream.ax = 0xc8;
    stream.helper_segment = *segment; stream.helper_offset = 0x0c98; stream.remaining = 1;
    std::optional<MillenniumDosResearchTextPlacement> placement;
    for (unsigned budget = 0; budget < 24; ++budget) {
        const auto op = memory.read_dos_owned_byte(*segment, stream.helper_offset);
        if (!op) return out;
        if (!*op) {
            if (stream.helper_offset != 0x0cac || !placement
                || !put(0x05ca, W::word, 0x0cad) || !put(0x05cc, W::word, *segment)) return out;
            auto view = millennium_dos_research_presentation(prior.generation,
                std::span<const MillenniumDosResearchTextPlacement>(&*placement, 1));
            if (!view || view->selected_text.size() != 1) return out;
            view->selected_text[0].transparent_background = false;
            view->selected_text[0].background_pixels.clear();
            out.checkpoint = prior; out.checkpoint.next_instruction = 0xa265; out.checkpoint.ax = 0xc8;
            out.memory = std::move(memory); out.vga = std::move(vga); out.presentation = std::move(*view);
            out.accepted = true; out.error.clear(); return out;
        }
        if (stream.helper_offset == 0x0c9f) {
            const auto read_word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
                const auto lo = memory.read_dos_owned_byte(driver_segment, at);
                const auto hi = memory.read_dos_owned_byte(driver_segment, at + 1U);
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto cursor = read_word(0x20), fg = read_word(0x688), bg = read_word(0x68a);
            if (!cursor || !fg || !bg) return out;
            placement = capture_millennium_dos_research_text_placement(memory, driver_segment, *token, *cursor, *fg, *bg);
            if (!placement) return out;
        }
        const bool glyph = *op >= 0x20;
        if (glyph) {
            const auto read_word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
                const auto lo = memory.read_dos_owned_byte(driver_segment, at);
                const auto hi = memory.read_dos_owned_byte(driver_segment, at + 1U);
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto cursor = read_word(0x20), fg = read_word(0x688), bg = read_word(0x68a);
            if (!cursor || !fg || !bg || *fg > 0x7f8 || *bg > 0x7f8) return out;
            try {
                MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                    {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
                MillenniumDosInt93EgaDrawObservation draw;
                draw.sequence = 1; draw.handler_segment = driver_segment;
                draw.handler_offset = session.profile().handler_offsets[1];
                draw.ah = 1; draw.al = *op; draw.cursor_word = *cursor;
                for (unsigned p = 0; p < 4; ++p) {
                    const auto f = read_word(*fg + p * 2U), b = read_word(*bg + p * 2U);
                    if (!f || !b) return out;
                    draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
                }
                const auto drawn = session.observe_ega_draw(draw);
                const auto ports = vga.execute_ega_opaque_text_ports(driver, drawn.port_writes, prior.generation);
                if (!ports.accepted) { out.error = ports.error; return out; }
            } catch (const std::exception& e) { out.error = e.what(); return out; }
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga.checkpoint());
        if (!step.accepted || step.checkpoint.next_instruction != 0x067b || step.checkpoint.next_target != 0x05f7
            || step.checkpoint.helper_segment != *segment || step.checkpoint.helper_offset <= stream.helper_offset
            || step.checkpoint.helper_offset > 0x0cac || step.checkpoint.stream_call_depth) {
            out.error = step.error; return out;
        }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    out.error = "Base status heading exceeded its stream budget";
    return out;
}

} // namespace eon
