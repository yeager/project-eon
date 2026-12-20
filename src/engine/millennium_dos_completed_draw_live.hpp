#pragma once

#include "engine/millennium_dos_research_completed_list_draw.hpp"

namespace eon {

inline void store_millennium_dos_completed_draw_cursor(
    MillenniumDosPostGxSequenceCheckpoint& next, const MillenniumDosCompletedDrawCursor& c) {
    next.completed_draw_phase = static_cast<std::uint8_t>(c.phase) + 1U;
    next.completed_draw_index = c.index; next.completed_draw_target = c.target;
    next.completed_draw_argument = c.argument; next.completed_draw_return = c.return_instruction;
}

[[nodiscard]] inline MillenniumDosCompletedDrawCursor millennium_dos_completed_draw_cursor(
    const MillenniumDosPostGxSequenceCheckpoint& s) {
    return {static_cast<MillenniumDosCompletedDrawPhase>(s.completed_draw_phase - 1U),
        s.game_segment, s.completed_draw_index, s.completed_draw_target,
        s.completed_draw_argument, s.completed_draw_return};
}

// Schedule the real $05f7/$0666 stream or the $0b76 wait from a checked
// completed-list cursor. Callers apply the effects before using this state.
[[nodiscard]] inline bool schedule_millennium_dos_completed_draw(
    MillenniumDosPostGxSequenceCheckpoint& next, const MillenniumDosCompletedDrawCursor& c,
    const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects) {
    store_millennium_dos_completed_draw_cursor(next, c);
    using P = MillenniumDosCompletedDrawPhase;
    if (c.phase == P::wait) {
        next.next_instruction = 0x9dca; next.next_target = 0x0b76;
        next.helper_segment = next.helper_offset = 0; next.remaining = 0;
        return true;
    }
    if (c.phase != P::template_stream && c.phase != P::graphics) return false;
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, next.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (c.phase == P::template_stream) {
        next.helper_segment = next.game_segment; next.helper_offset = c.argument;
    } else {
        const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
            if (at >= 0xffffU) return std::nullopt;
            const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
            const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto seg = word(next.game_segment, 0x0116);
        if (!seg || !*seg || c.argument > 0x7fff) return false;
        const auto offset = word(*seg, c.argument * 2U);
        if (!offset) return false;
        next.helper_segment = *seg; next.helper_offset = *offset;
        put(0x05c8, MemoryTransferElementWidth::byte, 0);
    }
    if (!memory.read_dos_owned_byte(next.helper_segment, next.helper_offset)) return false;
    next.ax = c.argument; next.next_instruction = 0x067b; next.next_target = 0x05f7;
    next.remaining = 1;
    return true;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
resume_millennium_dos_completed_draw_stream(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Completed list stream requires the owned pending draw";
    if (!prior.completed_draw_phase || prior.completed_draw_phase > 2
        || prior.next_instruction != 0x067b || prior.next_target != 0x05f7) return out;
    const auto c = millennium_dos_completed_draw_cursor(prior);
    const auto draw = advance_millennium_dos_completed_list_draw(
        game, memory, c, c.target, c.return_instruction);
    if (!draw.accepted) return out;
    out.effects = {"millennium-completed-draw-return-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x05ca, static_cast<std::uint16_t>(prior.helper_offset + 1U));
    put(0x05cc, prior.helper_segment);
    for (auto effect : draw.effects.effects) {
        effect.order = out.effects.effects.size() + 1U; out.effects.effects.push_back(effect);
    }
    out.checkpoint = prior; out.checkpoint.helper_segment = out.checkpoint.helper_offset = 0;
    out.checkpoint.remaining = 0;
    if (!schedule_millennium_dos_completed_draw(out.checkpoint, draw.cursor, memory, out.effects)) return out;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
