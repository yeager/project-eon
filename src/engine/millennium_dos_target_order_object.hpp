#pragma once

#include "engine/millennium_dos_target_order_inline.hpp"
#include "engine/millennium_dos_home_order_mcga_presentation.hpp"
#include "engine/millennium_dos_research_presentation.hpp"

namespace eon {

struct MillenniumDosTargetOrderObjectResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosF4LabelPresentation> presentation;
};

// $aecf restores the object segment. $aed5 calls $05f7 at object+1.
// State three retains the selected object while its destination is in +$0f.
// Publish the nested celestial name and Base suffix together.
[[nodiscard]] inline MillenniumDosTargetOrderObjectResult
render_millennium_dos_target_order_object(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosTargetOrderObjectResult out;
    out.error = "Target order object requires its owned state-three template";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaecf || caller.next_target
        || caller.helper_segment || caller.helper_offset || caller.remaining || caller.stream_call_depth
        || (caller.ax != 0x42 && caller.ax != 0x47) || game.size() != 54391 || bank.size() != 12494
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
    for (const auto& [start, count] : {std::pair{0xaec5U, 0x13U}, {0x05f7U, 27U}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment
        || word(cs, 0xda2a) != caller.si || caller.si < 4 || (caller.si - 4U) % 0x50U
        || (caller.si - 4U) / 0x50U >= 32
        || (byte(*pool, caller.si) != 1 && byte(*pool, caller.si) != 6)
        || word(*pool, caller.si + 0x1aU) != 3 || word(cs, 0xada6) != byte(*pool, caller.si + 0x0fU)
        || word(*pool, caller.si + 0x10U) != word(cs, 0xada8)
        || word(*pool, caller.si + 0x12U) != word(cs, 0xadaa) || word(cs, 0x05ca) != 0xaecf
        || word(cs, 0x05cc) != cs || byte(cs, 0x05c8) != 0) return out;
    const auto category = byte(*pool, caller.si + 0x0eU), target = byte(*pool, caller.si + 0x0fU);
    if (byte(*pool, caller.si) == 1) {
        if (caller.ax != 0x42 || !category || *category < 8 || *category >= 46 || !target || *target < 8 || *target >= 46
            || caller.cx != (0x0300U | *target)) return out;
        bool terminated = false;
        for (unsigned i = 1; i <= 11; ++i) {
            const auto v = byte(*pool, caller.si + i);
            if (!v || (!*v && i == 1) || (terminated && *v)
                || (*v && (*v < 0x20 || *v >= 0x80))) return out;
            if (!*v) terminated = true;
        }
        if (byte(*pool, caller.si + 11U) != 0) return out;
        auto memory = initial;
        auto stream = caller;
        stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
        stream.helper_segment = *pool; stream.helper_offset = static_cast<std::uint16_t>(caller.si + 1U);
        stream.remaining = 1;
        MillenniumDosF4LabelPresentation view; view.generation = caller.generation;
        // Only the source-generated PRB prefix has a translation. Keep the
        // number and any saved/custom name pixels owned by the original field.
        if (byte(*pool, caller.si + 1U) == 'P' && byte(*pool, caller.si + 2U) == 'R'
            && byte(*pool, caller.si + 3U) == 'B') {
            const auto token = std::ranges::find_if(admitted, [&](const auto& t) {
                return t.id == "millennium.dos.probe-name-prefix" && t.source_language == "en"
                    && t.source_leaf == "2200AD.EXE" && t.source_sha256
                    == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
                    && t.source_offset == 0x8ae7 && t.source_size == 3 && t.original_text == "PRB"
                    && t.canonical_english == "Probe";
            });
            if (token == admitted.end() || game[0x8ae7] != 'P' || game[0x8ae8] != 'R'
                || game[0x8ae9] != 'B') return out;
            if (vga.current_mode == 0x13) {
                const auto cell = capture_millennium_dos_home_order_mcga_text(memory, vga,
                    caller.generation, cs, driver_segment, *token);
                if (!cell) return out;
                view.selected_text.push_back(*cell);
            } else if (vga.current_mode == 0x0e && vga.generation == caller.generation) {
                const auto dw = [&](unsigned at) -> std::optional<std::uint16_t> {
                    const auto lo = byte(driver_segment, at), hi = byte(driver_segment, at + 1U);
                    if (!lo || !hi) return std::nullopt;
                    return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
                };
                const auto pos = dw(0x20), fg = dw(0x688), bg = dw(0x68a);
                if (!pos || !fg || !bg) return out;
                const auto p = capture_millennium_dos_research_text_placement(memory, driver_segment,
                    *token, *pos, *fg, *bg);
                if (!p) return out;
                view.selected_text.push_back({*token, static_cast<std::uint16_t>((*pos % 80U) * 8U),
                    static_cast<std::uint16_t>(*pos / 80U), 48, 8, 48, p->foreground_index,
                    p->background_index, true, true, p->background_pixels});
            } else return out;
        }
        for (unsigned budget = 0; budget < 13; ++budget) {
            const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
            if (!op) return out;
            if (!*op && !stream.stream_call_depth) {
                if (stream.helper_offset > caller.si + 11U) return out;
                NativeRuntimeEffectBatch effects{"target-order-name-return-" + std::to_string(memory.revision()), true, {
                    {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(stream.helper_offset + 1U)},
                    {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, *pool}}};
                if (!memory.apply(effects).accepted) return out;
                out.checkpoint = caller; out.checkpoint.next_instruction = 0xaed8;
                out.memory = std::move(memory);
                out.presentation = std::move(view);
                out.accepted = true; out.error.clear(); return out;
            }
            const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
            if (!step.accepted || step.checkpoint.next_instruction != 0x067b
                || step.checkpoint.next_target != 0x05f7 || step.checkpoint.stream_call_depth) {
                out.error = step.error; return out;
            }
            if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
            stream = step.checkpoint;
        }
        return out;
    }
    if (caller.ax != 0x47 || !category || *category < 8 || *category >= 46 || !target || *target < 8 || *target >= 46
        || caller.cx != (0x0300U | *target) || word(*pool, caller.si + 2U) != (*category << 8U)
        || byte(*pool, caller.si + 1U) != 0x1a || byte(*pool, caller.si + 9U) != 0)
        return out;
    for (unsigned i = 0; i < 5; ++i)
        if (byte(*pool, caller.si + 4U + i) != game[0x8b5aU + i]) return out;
    const unsigned entry = *category * 2U;
    const auto start = word(*bank_segment, entry);
    if (!start || *start != static_cast<unsigned>(bank[entry] | (bank[entry + 1U] << 8U))
        || *start >= bank.size()) return out;
    const auto find_token = [&](std::string_view leaf, unsigned offset, unsigned size) -> const AdmittedGameText* {
        const auto it = std::ranges::find_if(admitted, [&](const auto& t) {
            return t.source_language == "en" && t.source_leaf == leaf && t.source_offset == offset
                && t.source_size == size && t.original_text.size() == size
                && t.source_sha256 == (leaf == "2200AD.EXE"
                    ? "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
                    : "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
        });
        if (it == admitted.end()) return nullptr;
        const auto definitions = game_text_definitions();
        const auto def = std::ranges::find_if(definitions, [&](const auto& d) {
            return d.game == Game::millennium && d.platform == Platform::dos && d.id == it->id
                && d.source_language == it->source_language && d.source_leaf == it->source_leaf
                && d.source_sha256 == it->source_sha256 && d.source_offset == it->source_offset
                && d.source_size == it->source_size && d.original_text == it->original_text
                && d.canonical_english == it->canonical_english;
        });
        return def == definitions.end() ? nullptr : &*it;
    };
    const AdmittedGameText* planet = nullptr;
    for (const auto& t : admitted)
        if (t.source_leaf == "2200AD4.BIN" && t.source_offset == *start) {
            const auto* candidate = find_token("2200AD4.BIN", *start, static_cast<unsigned>(t.source_size));
            if (candidate) { planet = candidate; break; }
        }
    const auto* base = find_token("2200AD.EXE", 0x8b5a, 5);
    if (!planet || !base || base->id != "millennium.dos.home-order.base" || *start + planet->source_size >= bank.size()
        || bank[*start + planet->source_size] != 0) return out;
    for (unsigned i = 0; i < planet->source_size; ++i)
        if (bank[*start + i] != static_cast<std::uint8_t>(planet->original_text[i])
            || bank[*start + i] < 0x20 || bank[*start + i] >= 0x80) return out;
    auto memory = initial;
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *pool; stream.helper_offset = static_cast<std::uint16_t>(caller.si + 1U);
    stream.remaining = 1;
    MillenniumDosF4LabelPresentation view;
    view.generation = caller.generation;
    const auto capture = [&](const AdmittedGameText& token) {
        if (vga.current_mode == 0x13) {
            const auto cell = capture_millennium_dos_home_order_mcga_text(
                memory, vga, caller.generation, cs, driver_segment, token);
            if (!cell) return false;
            view.selected_text.push_back(*cell);
            return true;
        }
        if (vga.current_mode != 0x0e) return true;
        const auto read_word = [&](unsigned at) -> std::optional<std::uint16_t> {
            const auto lo = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at));
            const auto hi = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at + 1U));
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto pos = read_word(0x20), fg = read_word(0x688), bg = read_word(0x68a);
        if (!pos || !fg || !bg) return false;
        const auto p = capture_millennium_dos_research_text_placement(memory, driver_segment, token, *pos, *fg, *bg);
        if (!p) return false;
        const unsigned width = static_cast<unsigned>(token.source_size) * 16U;
        view.selected_text.push_back({token, static_cast<std::uint16_t>((*pos % 80U) * 8U),
            static_cast<std::uint16_t>(*pos / 80U), static_cast<std::uint16_t>(width), 8,
            static_cast<std::uint16_t>(width), p->foreground_index, p->background_index, true, true,
            p->background_pixels});
        return true;
    };
    bool planet_captured = false, base_captured = false;
    for (unsigned budget = 0; budget < 64; ++budget) {
        const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
        if (!op) return out;
        if (stream.helper_segment == *bank_segment && stream.helper_offset == *start && !planet_captured) {
            if (!capture(*planet)) return out;
            planet_captured = true;
        }
        if (stream.helper_segment == *pool && stream.helper_offset == caller.si + 4U && !base_captured) {
            if (!capture(*base)) return out;
            base_captured = true;
        }
        if (!*op && !stream.stream_call_depth) {
            if (stream.helper_segment != *pool || stream.helper_offset != caller.si + 9U
                || !planet_captured || !base_captured) return out;
            NativeRuntimeEffectBatch effects{"target-order-object-return-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(stream.helper_offset + 1U)},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, *pool}}};
            if (!memory.apply(effects).accepted) return out;
            out.checkpoint = caller; out.checkpoint.next_instruction = 0xaed8;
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
    out.error = "Target order object exceeded its stream budget";
    return out;
}

} // namespace eon
