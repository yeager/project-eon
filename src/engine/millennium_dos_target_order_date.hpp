#pragma once

#include "engine/millennium_dos_target_order_value.hpp"

namespace eon {

struct MillenniumDosTargetOrderDateResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosF4LabelPresentation> presentation;
};

// $af28 saves SI, calls $0666 with $6c, and restores SI at $af2c.
// The numeric formatter begins at $af2d and is a separate boundary.
[[nodiscard]] inline MillenniumDosTargetOrderDateResult
render_millennium_dos_target_order_date(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosTargetOrderDateResult out;
    out.error = "Target order date requires the owned value branch";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaf28 || caller.next_target
        || caller.ax != 0x6c || !caller.dx || caller.helper_segment || caller.helper_offset
        || caller.remaining || caller.stream_call_depth || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = caller.game_segment;
    out.error = "Target order date code differs from owned game";
    for (const auto& [start, count] : {std::pair{0xaf28U, 6U}, {0x0666U, 0x1cU},
            {0x05f7U, 27U}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    out.error = "Target order date object or bank state differs";
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116), object = word(cs, 0xda2a);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment || !object
        || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || caller.si != *object + 0x10U || (byte(*pool, *object) != 1 && byte(*pool, *object) != 6)
        || word(*pool, *object + 0x1aU) != 3 || byte(cs, 0x05c8) != 0
        || word(*bank_segment, 0xd8) != 0x78a || word(*bank_segment, 0xd2) != 0x76e) return out;
    const auto lo = byte(*pool, *object + 0x10U), hi = byte(*pool, *object + 0x11U);
    const auto upper = word(*pool, *object + 0x12U);
    if (!lo || !hi || !upper || caller.dx != static_cast<std::uint16_t>(static_cast<std::uint8_t>(*lo + *hi) + *upper)) return out;
    out.error = "Target order date stream differs";
    for (const auto& [start, size] : {std::pair{0x78aU, 0x27U}, {0x76eU, 4U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(*bank_segment, start + i) != bank[start + i]) return out;
    constexpr std::array<unsigned, 5> offsets{0x794, 0x798, 0x79b, 0x79e, 0x7ac};
    out.error = "Target order date text lacks admission";
    constexpr std::array<std::string_view, 5> keys{"millennium.dos.home-order.date-year",
        "millennium.dos.home-order.date-day", "millennium.dos.home-order.date-hour",
        "millennium.dos.home-order.date-minute", "millennium.dos.home-order.eta"};
    std::array<const AdmittedGameText*, 5> tokens{};
    const auto defs = game_text_definitions();
    for (unsigned i = 0; i < offsets.size(); ++i) {
        out.error = "Target order date text lacks admission " + std::to_string(i);
        const unsigned size = i == 4 ? 4U : 1U;
        const auto token = std::ranges::find_if(admitted, [&](const auto& t) {
            return t.id == keys[i] && t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && t.source_offset == offsets[i] && t.source_size == size && t.original_text.size() == size;
        });
        if (token == admitted.end()) return out;
        out.error = "Target order date text bytes differ " + std::to_string(i);
        for (unsigned j = 0; j < size; ++j)
            if (bank[offsets[i] + j] != static_cast<std::uint8_t>(token->original_text[j])) {
                out.error += " byte " + std::to_string(j) + " got "
                    + std::to_string(bank[offsets[i] + j]) + " expected "
                    + std::to_string(static_cast<unsigned char>(token->original_text[j]));
                return out;
            }
        const auto def = std::ranges::find_if(defs, [&](const auto& d) {
            return d.game == Game::millennium && d.platform == Platform::dos && d.id == token->id
                && d.source_leaf == token->source_leaf && d.source_sha256 == token->source_sha256
                && d.source_offset == token->source_offset && d.source_size == token->source_size
                && d.original_text == token->original_text && d.canonical_english == token->canonical_english;
        });
        if (def == defs.end()) { out.error = "Target order date definition differs " + std::to_string(i); return out; }
        tokens[i] = &*token;
    }
    auto memory = initial;
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *bank_segment; stream.helper_offset = 0x78a; stream.remaining = 1;
    MillenniumDosF4LabelPresentation view;
    view.generation = caller.generation;
    out.error = "Target order date presentation lacks owned pixels";
    std::array<bool, 5> captured{};
    for (unsigned budget = 0; budget < 96; ++budget) {
        const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
        if (!op) return out;
        for (unsigned i = 0; i < offsets.size(); ++i) {
            if (stream.helper_segment != *bank_segment || stream.helper_offset != offsets[i] || captured[i]) continue;
            const auto& token = *tokens[i];
            if (vga.current_mode == 0x13) {
                const auto cell = capture_millennium_dos_home_order_mcga_text(memory, vga,
                    caller.generation, cs, driver_segment, token);
                if (!cell) return out;
                view.selected_text.push_back(*cell);
            } else if (vga.current_mode == 0x0e && vga.generation == caller.generation) {
                const auto dw = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
                    const auto lo = memory.read_dos_owned_byte(driver_segment, at);
                    const auto hi = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at + 1U));
                    if (!lo || !hi) return std::nullopt;
                    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
                };
                const auto pos = dw(0x20), fg = dw(0x688), bg = dw(0x68a);
                if (!pos || !fg || !bg) return out;
                const auto p = capture_millennium_dos_research_text_placement(
                    memory, driver_segment, token, *pos, *fg, *bg);
                if (!p) return out;
                const auto width = static_cast<std::uint16_t>(token.source_size * 16U);
                view.selected_text.push_back({token, static_cast<std::uint16_t>((*pos % 80U) * 8U),
                    static_cast<std::uint16_t>(*pos / 80U), width, 8, width,
                    p->foreground_index, p->background_index, true, true, p->background_pixels});
            } else return out;
            captured[i] = true;
        }
        if (!*op && !stream.stream_call_depth) {
            if (stream.helper_segment != *bank_segment || stream.helper_offset != 0x7b0
                || !std::ranges::all_of(captured, [](bool v) { return v; })) return out;
            NativeRuntimeEffectBatch effects{"home-order-date-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0x7b1},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, *bank_segment}}};
            if (!memory.apply(effects).accepted) return out;
            out.checkpoint = caller; out.checkpoint.next_instruction = 0xaf2d;
            out.memory = std::move(memory); out.presentation = std::move(view);
            out.accepted = true; out.error.clear(); return out;
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.next_instruction != 0x067b
            || step.checkpoint.next_target != 0x05f7 || step.checkpoint.stream_call_depth > 1) {
            out.error = step.error; return out;
        }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    out.error = "Target order date exceeded its stream budget";
    return out;
}

} // namespace eon
