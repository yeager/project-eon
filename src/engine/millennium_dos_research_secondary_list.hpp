#pragma once

#include "engine/millennium_dos_f4_list_drawing.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

struct MillenniumDosSecondaryListStep {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    MillenniumDosF4DrawCursor cursor;
};

// $9fcd calls $9dd5 with mode 6. The list has the same layout as F4,
// and the row renderer uses the same $9e30–$9ea6 calls.
[[nodiscard]] inline MillenniumDosSecondaryListStep begin_millennium_dos_secondary_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t instruction, std::uint16_t target) {
    MillenniumDosSecondaryListStep out;
    if (!generation || !cs || instruction != 0x9fcd || target != 0x9dd5 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9dd5U, 0xb8U}, {0x9fcdU, 0x13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda13) != 6 || byte(0xda1e) != 0 || byte(0x07d8) != 0
        || word(0x2814) != 0x2aa6 || word(0x2816) != 38) return out;
    constexpr std::array<std::uint16_t, 6> layout{8, 8, 10, 13, 13, 0x0705};
    for (unsigned i = 0; i < layout.size(); ++i)
        if (word(0x97aaU + 2U * i) != layout[i]) return out;
    out.effects = {"millennium-secondary-list-prefix-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x9726, 6, W::word); put(0x972a, 0x2aa6, W::word); put(0x972e, 38, W::word);
    for (unsigned i = 0; i < 5; ++i) put(0x9758U + 2U * i, layout[i], W::word);
    put(0x7c13, layout[5], W::word); put(0x9ccf, 8, W::byte); put(0x9cd0, 21, W::byte);
    put(0x7c16, 15, W::byte);
    out.cursor = {MillenniumDosF4DrawCall::template_stream, cs, 0, 0x05f7, 0x7c12, 0x9e30};
    out.accepted = true;
    return out;
}

// Resume only after the indicated call. F4's renderer requires mode 7;
// this variant preserves mode 6 and returns to the $9fcd caller.
[[nodiscard]] inline MillenniumDosSecondaryListStep advance_millennium_dos_secondary_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosF4DrawCursor& previous, std::uint16_t target, std::uint16_t instruction) {
    MillenniumDosSecondaryListStep out;
    const auto cs = previous.segment;
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || previous.target != target
        || previous.return_instruction != instruction || memory.read_dos_owned_byte(cs, 0xda13) != 6
        || detail::millennium_f4_draw_word(memory, cs, 0x972a) != 0x2aa6
        || detail::millennium_f4_draw_word(memory, cs, 0x972e) != 38
        || detail::millennium_f4_draw_word(memory, cs, 0x975c) != 10
        || detail::millennium_f4_draw_word(memory, cs, 0x975e) != 13
        || detail::millennium_f4_draw_word(memory, cs, 0x9760) != 13
        || detail::millennium_f4_draw_word(memory, cs, 0x9ccf) != 0x1508) return out;
    for (unsigned i = 0; i < 0x77U; ++i)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x9e30U + i))
            != game[0x9d30U + i]) return out;
    out.effects = {"millennium-secondary-list-draw-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto row = [&](unsigned index) {
        if (index >= 38) return false;
        const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x2aa6U + index * 0x1cU + 7U));
        if (!value) return false;
        const unsigned color_index = *value == 0 ? 4U : *value < 100 ? 5U : *value == 100 ? 6U : 0U;
        const auto color = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x9730U + color_index));
        if (!color) return false;
        put(0x7c13, static_cast<std::uint16_t>(((8U + index % 13U) << 8U) | (5U + index / 13U * 10U)),
            MemoryTransferElementWidth::word);
        put(0x7c16, *color, MemoryTransferElementWidth::byte);
        out.cursor = {MillenniumDosF4DrawCall::template_stream, cs, static_cast<std::uint16_t>(index),
            0x05f7, 0x7c12, 0x9e7b};
        return true;
    };
    if (previous.call == MillenniumDosF4DrawCall::template_stream && target == 0x05f7) {
        if (previous.argument != 0x7c12) return {};
        if (instruction == 0x9e30 && previous.index == 0) {
            out.cursor = {MillenniumDosF4DrawCall::graphics, cs, 0, 0x0666, 0x00b7, 0x9e3f};
        } else if (instruction == 0x9e7b && previous.index < 38) {
            const auto graphics = detail::millennium_f4_draw_word(memory, cs,
                static_cast<std::uint16_t>(0x2aa8U + previous.index * 0x1cU));
            if (!graphics || *graphics > 0x7fff) return {};
            out.cursor = {MillenniumDosF4DrawCall::graphics, cs, previous.index, 0x0666, *graphics, 0x9e7f};
        } else return {};
    } else if (previous.call == MillenniumDosF4DrawCall::graphics && target == 0x0666) {
        if (instruction == 0x9fd8 && previous.index == 38 && previous.argument == 0x002f
            && memory.read_dos_owned_byte(cs, 0xda1e) == 0x0a) {
            put(0x9726, 0, MemoryTransferElementWidth::word);
            out.cursor = {MillenniumDosF4DrawCall::complete, cs, 38, 0x0bdf, 0, 0x9fe0};
        }
        else if (instruction == 0x9e3f && previous.index == 0 && previous.argument == 0x00b7) { if (!row(0)) return {}; }
        else if (instruction == 0x9e7f && previous.index < 38) {
            if (detail::millennium_f4_draw_word(memory, cs,
                static_cast<std::uint16_t>(0x2aa8U + previous.index * 0x1cU)) != previous.argument) return {};
            if (previous.index < 37) { if (!row(previous.index + 1U)) return {}; }
            else {
                put(0x9726, 0, MemoryTransferElementWidth::word);
                put(0xda1e, 1, MemoryTransferElementWidth::byte);
                out.cursor = {MillenniumDosF4DrawCall::wait, cs, 38, 0x0b76, 0, 0x9ea6};
            }
        } else return {};
    } else if (previous.call == MillenniumDosF4DrawCall::wait && target == 0x0b76
        && instruction == 0x9ea6 && previous.index == 38
        && detail::millennium_f4_draw_word(memory, cs, 0x9726) == 0
        && memory.read_dos_owned_byte(cs, 0xda1e) == 1) {
        put(0xda1e, 0x0a, MemoryTransferElementWidth::byte);
        put(0x75a9, 0, MemoryTransferElementWidth::byte);
        put(0x75aa, 0, MemoryTransferElementWidth::word);
        out.cursor = {MillenniumDosF4DrawCall::graphics, cs, 38, 0x0666, 0x002f, 0x9fd8};
    } else return {};
    out.accepted = true;
    return out;
}

// Schedule the actual $05f7 stream for both template and indexed graphics
// calls. The shared stream executor owns the individual opcodes and returns.
[[nodiscard]] inline bool schedule_millennium_dos_secondary_list(
    MillenniumDosPostGxSequenceCheckpoint& next, const MillenniumDosF4DrawCursor& c,
    const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects) {
    next.f4_draw = c;
    next.helper_segment = next.helper_offset = next.remaining = 0;
    if (c.call == MillenniumDosF4DrawCall::wait) {
        next.next_instruction = 0x9ea6; next.next_target = 0x0b76; return true;
    }
    if (c.call == MillenniumDosF4DrawCall::complete) {
        next.next_instruction = 0x9fe0; next.next_target = 0x0bdf; return true;
    }
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        if (at >= 0xffffU) return std::nullopt;
        const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (c.call == MillenniumDosF4DrawCall::template_stream) {
        next.helper_segment = next.game_segment; next.helper_offset = c.argument;
    } else if (c.call == MillenniumDosF4DrawCall::graphics) {
        const auto seg = word(next.game_segment, 0x0116);
        if (!seg || !*seg || c.argument > 0x7fff) return false;
        const auto offset = word(*seg, c.argument * 2U);
        if (!offset) return false;
        next.helper_segment = *seg; next.helper_offset = *offset;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, next.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    } else return false;
    if (!memory.read_dos_owned_byte(next.helper_segment, next.helper_offset)) return false;
    next.ax = c.argument; next.next_instruction = 0x067b; next.next_target = 0x05f7; next.remaining = 1;
    return true;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_secondary_list_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Secondary list stream requires an owned pending call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.secondary_list_active || prior.next_instruction != 0x067b || prior.next_target != 0x05f7
        || prior.remaining != 1 || !prior.helper_segment || prior.ax != prior.f4_draw.argument
        || memory.read_dos_owned_byte(prior.helper_segment, prior.helper_offset) != 0) return out;
    const auto& cursor = prior.f4_draw;
    const auto draw = advance_millennium_dos_secondary_list(game, memory, cursor,
        cursor.target, cursor.return_instruction);
    if (!draw.accepted) return out;
    out.effects = {"millennium-secondary-list-stream-return-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x05ca, static_cast<std::uint16_t>(prior.helper_offset + 1U)); put(0x05cc, prior.helper_segment);
    for (auto effect : draw.effects.effects) {
        effect.order = out.effects.effects.size() + 1U; out.effects.effects.push_back(effect);
    }
    out.checkpoint = prior;
    if (!schedule_millennium_dos_secondary_list(out.checkpoint, draw.cursor, memory, out.effects)) return out;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
