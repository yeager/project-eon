#pragma once

#include "engine/millennium_dos_research_kind_one_return.hpp"

namespace eon {

// Kind two updates a base counter without creating an object. At $b2ab,
// $b290 returns immediately if the pool is empty. Preserve that path as well
// as the existing nonempty scan, and publish memory only after all returns.
struct MillenniumDosResearchKindTwoReturn {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

[[nodiscard]] inline MillenniumDosResearchKindTwoReturn
finish_millennium_dos_research_kind_two_return(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& initial, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosResearchKindTwoReturn out;
    out.error = "Kind-two return requires the owned completed counter and sound boundary";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || !prior.status_update_selector_one || prior.research_timer_phase != 5
        || prior.next_instruction != 0x890b || prior.next_target != 0xbcf4 || !prior.research_timer_project
        || prior.research_timer_slot || prior.si != 0x281bU + prior.research_timer_project) return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto counter = word(0x12ee), count = word(0xda27);
    const auto flags = byte(0xdb19);
    if (byte(prior.si) != 2 || byte(prior.si + 6U) != 100 || byte(0x1306) != 100
        || word(0x1302) != prior.research_timer_project || !counter || !*counter || *counter > 100
        || !flags || !(*flags & 4U) || !count || *count > 32) return out;
    if (*count) {
        const auto shared = finish_millennium_dos_kind_one_return(game, initial, prior);
        out.accepted = shared.accepted; out.error = shared.error;
        out.memory = shared.memory; out.checkpoint = shared.checkpoint;
        return out;
    }
    for (unsigned i = 0; i < 4; ++i) if (byte(0x93bbU + i) != 0) return out;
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
    const auto status = finish_millennium_dos_status_selector_one_after_events(
        game, returned, memory, prior.research_timer_saved_da20);
    if (!status.accepted) { out.error = status.error; return out; }
    applied = memory.apply(status.effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.checkpoint = status.checkpoint;
    out.checkpoint.research_timer_phase = 0;
    out.checkpoint.research_timer_saved_da20 = out.checkpoint.research_timer_project = 0;
    out.checkpoint.research_timer_slot = 0; out.checkpoint.status_sprite_restore_phase = 0;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
