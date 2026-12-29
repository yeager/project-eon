#pragma once

#include "engine/millennium_dos_target_order_transit.hpp"

namespace eon {

struct MillenniumDosTargetOrderCategoryResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosF4LabelPresentation::SelectedText> label;
};

// $aee7 selects $6b, then $aeed pops the CX saved at $aeb4.
// State three is odd, so CL contains the selected destination.
// $aeef masks it to six bits before $0666.
[[nodiscard]] inline MillenniumDosTargetOrderCategoryResult
render_millennium_dos_target_order_category(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosTargetOrderCategoryResult out;
    out.error = "Target order category requires the owned transit return";
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || !caller.map_navigation || caller.next_instruction != 0xaee7 || caller.next_target
        || caller.ax != 0x113 || caller.helper_segment || caller.helper_offset || caller.remaining
        || caller.stream_call_depth || game.size() != 54391 || bank.size() != 12494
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
    for (const auto& [start, count] : {std::pair{0xaee7U, 0x27U}, {0x0666U, 0x1cU},
            {0x05f7U, 27U}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x0114), bank_segment = word(cs, 0x0116);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment
        || word(cs, 0xda2a) != caller.si || caller.si < 4 || (caller.si - 4U) % 0x50U
        || (caller.si - 4U) / 0x50U >= 32
        || (byte(*pool, caller.si) != 1 && byte(*pool, caller.si) != 6)
        || word(*pool, caller.si + 0x1aU) != 3 || !word(cs, 0xada6)
        || word(cs, 0xada6) != byte(*pool, caller.si + 0x0fU)
        || word(*pool, caller.si + 0x10U) != word(cs, 0xada8)
        || word(*pool, caller.si + 0x12U) != word(cs, 0xadaa) || word(cs, 0x05ca) != 0x12e5
        || word(cs, 0x05cc) != *bank_segment || byte(cs, 0x05c8) != 0) return out;
    const auto category = byte(*pool, caller.si + 0x0fU);
    if (!category || *category < 8 || *category >= 46 || caller.cx != (0x0300U | *category)) return out;
    const auto category_start = word(*bank_segment, *category * 2U);
    if (word(*bank_segment, 0xd6) != 0x77e || word(*bank_segment, 0xd2) != 0x76e
        || !category_start || *category_start >= bank.size()) return out;
    const auto token = std::ranges::find_if(admitted, [&](const auto& t) {
        return t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
            && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
            && t.source_offset == *category_start && t.source_size && t.source_size <= 12
            && t.original_text.size() == t.source_size;
    });
    if (token == admitted.end() || *category_start + token->source_size >= bank.size()
        || bank[*category_start + token->source_size] != 0) return out;
    const auto defs = game_text_definitions();
    const auto definition = std::ranges::find_if(defs, [&](const auto& d) {
        return d.game == Game::millennium && d.platform == Platform::dos && d.id == token->id
            && d.source_leaf == token->source_leaf && d.source_sha256 == token->source_sha256
            && d.source_offset == token->source_offset && d.source_size == token->source_size
            && d.original_text == token->original_text && d.canonical_english == token->canonical_english;
    });
    if (definition == defs.end()) return out;
    for (unsigned i = 0; i < token->source_size; ++i)
        if (bank[*category_start + i] != static_cast<std::uint8_t>(token->original_text[i])) return out;
    for (const auto& [start, size] : {std::pair{0x77eU, 12U}, {0x76eU, 4U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(*bank_segment, start + i) != bank[start + i]) return out;
    for (unsigned i = 0; i <= token->source_size; ++i)
        if (byte(*bank_segment, *category_start + i) != bank[*category_start + i]) return out;

    auto memory = initial;
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7; stream.ax = 0x6b;
    stream.helper_segment = *bank_segment; stream.helper_offset = 0x77e; stream.remaining = 1;
    const auto finish_stream = [&](std::uint16_t start, std::uint16_t end) -> bool {
        stream.helper_segment = *bank_segment; stream.helper_offset = start;
        stream.stream_call_depth = 0; stream.stream_return_frames = {};
        for (unsigned budget = 0; budget < 64; ++budget) {
            const auto op = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
            if (!op) return false;
            if (!*op && !stream.stream_call_depth) {
                if (stream.helper_segment != *bank_segment || stream.helper_offset != end) return false;
                NativeRuntimeEffectBatch effects{"target-order-category-return-" + std::to_string(memory.revision()), true, {
                    {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(end + 1U)},
                    {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, *bank_segment}}};
                return memory.apply(effects).accepted;
            }
            const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
            if (!step.accepted || step.checkpoint.next_instruction != 0x067b
                || step.checkpoint.next_target != 0x05f7 || step.checkpoint.stream_call_depth > 1) {
                out.error = step.error; return false;
            }
            if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return false;
            stream = step.checkpoint;
        }
        return false;
    };
    if (!finish_stream(0x77e, 0x789)) return out;
    if (vga.current_mode == 0x13) {
        out.label = capture_millennium_dos_home_order_mcga_text(memory, vga, caller.generation, cs, driver_segment, *token);
    } else if (vga.current_mode == 0x0e && vga.generation == caller.generation) {
        const auto driver_word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
            const auto lo = memory.read_dos_owned_byte(driver_segment, at);
            const auto hi = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at + 1U));
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto pos = driver_word(0x20), fg = driver_word(0x688), bg = driver_word(0x68a);
        if (!pos || !fg || !bg) return out;
        const auto p = capture_millennium_dos_research_text_placement(memory, driver_segment, *token, *pos, *fg, *bg);
        if (!p) return out;
        const auto width = static_cast<std::uint16_t>(token->source_size * 16U);
        out.label = MillenniumDosF4LabelPresentation::SelectedText{*token,
            static_cast<std::uint16_t>((*pos % 80U) * 8U), static_cast<std::uint16_t>(*pos / 80U),
            width, 8, width, p->foreground_index, p->background_index, true, true, p->background_pixels};
    }
    if (!out.label) return out;
    stream.ax = *category;
    if (!finish_stream(*category_start, static_cast<std::uint16_t>(*category_start + token->source_size))) return out;
    out.checkpoint = caller; out.checkpoint.next_instruction = 0xaf0e; out.checkpoint.ax = *category;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
