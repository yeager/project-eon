#pragma once

#include "engine/millennium_dos_research_object_list_rows.hpp"

namespace eon {

// Schedule the shared $05f7 stream executor or the actual cursor wait.
// The mode-five return reaches $75f3 after $b063 sets DA1E=$05.
[[nodiscard]] inline bool schedule_millennium_dos_research_object_list(
    MillenniumDosPostGxSequenceCheckpoint& next, const MillenniumDosF4DrawCursor& cursor,
    const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects) {
    if (cursor.call == MillenniumDosF4DrawCall::complete) {
        if (cursor.index != 39 || cursor.return_instruction != 0xb063 || cursor.target) return false;
        next.f4_draw = cursor;
        next.helper_segment = next.helper_offset = next.remaining = 0;
        next.next_instruction = 0x75f3; next.next_target = 0;
        return true;
    }
    return schedule_millennium_dos_secondary_list(next, cursor, memory, effects);
}

// The shared stream must actually return before this adapter resumes the
// mode-five loop. It deliberately does not use secondary_list_active.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_research_object_list_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research object list requires its owned stream return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x067b || prior.next_target != 0x05f7
        || prior.remaining != 1 || !prior.helper_segment || prior.ax != prior.f4_draw.argument
        || memory.read_dos_owned_byte(prior.game_segment, 0xda13) != 5
        || memory.read_dos_owned_byte(prior.helper_segment, prior.helper_offset) != 0) return out;
    const auto& cursor = prior.f4_draw;
    const auto draw = advance_millennium_dos_research_object_list_rows(
        game, memory, cursor, cursor.target, cursor.return_instruction);
    if (!draw.accepted) return out;
    out.effects = {"millennium-research-object-stream-return-" + std::to_string(memory.revision()), true, {}};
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
    if (!schedule_millennium_dos_research_object_list(out.checkpoint, draw.cursor, memory, out.effects))
        return out;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
