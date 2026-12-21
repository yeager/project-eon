#pragma once

#include "engine/millennium_dos_research_kind_one_production.hpp"
#include "engine/millennium_dos_research_secondary_clock.hpp"

namespace eon {

struct MillenniumDosKindOneReturn {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

// $890b queues the sound, $8636 refreshes the second slot, and $86e2
// resumes the status pass. Stop when $b290 enters the nonempty object scan.
[[nodiscard]] inline MillenniumDosKindOneReturn finish_millennium_dos_research_object_return(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& initial,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosKindOneReturn out;
    out.error = "Research object return requires the owned $890b sound boundary";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || !prior.status_update_selector_one || prior.research_timer_phase != 5
        || prior.next_instruction != 0x890b || prior.next_target != 0xbcf4 || !prior.research_timer_project
        || prior.si != 0x281bU + prior.research_timer_project
        || (initial.read_dos_owned_byte(prior.game_segment, prior.si) != 0
            && initial.read_dos_owned_byte(prior.game_segment, prior.si) != 1)) return out;
    auto memory = initial;
    MillenniumDosResearchCompletion request;
    request.accepted = true; request.generation = prior.generation; request.segment = prior.game_segment;
    request.project = prior.research_timer_project; request.next_instruction = 0x890b; request.next_target = 0xbcf4;
    const auto sound = return_millennium_dos_research_completion_sound(game, memory, request);
    if (!sound.accepted) { out.error = sound.error; return out; }
    auto applied = memory.apply(sound.effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    const auto dispatch = finish_millennium_dos_research_secondary_dispatch(game, memory, request, sound.returned);
    if (!dispatch.accepted) { out.error = dispatch.error; return out; }
    applied = memory.apply(dispatch.effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    auto returned = prior;
    returned.next_instruction = 0x86e2; returned.next_target = 0;
    const auto status = finish_millennium_dos_status_before_object_scan(
        game, returned, memory, prior.research_timer_saved_da20);
    if (!status.accepted) { out.error = status.error; return out; }
    applied = memory.apply(status.effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.checkpoint = status.checkpoint;
    out.checkpoint.research_timer_phase = 6;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosKindOneReturn finish_millennium_dos_kind_one_return(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    return finish_millennium_dos_research_object_return(game, memory, prior);
}

} // namespace eon
