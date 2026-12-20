#pragma once

#include "engine/deuteros_amiga_research_action_return_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_status_return_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchChangedDisplayEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    DeuterosAmigaChangedModeStreamEonResult stream;
    DeuterosAmigaTrainingPackedTextEonResult text;
    DeuterosAmigaPackedLabelEonResult label;
    DeuterosAmigaResearchInputWaitEon input;
};

// $20ae2 runs the same mode-one stream and indexed label services as
// Training. Admit only the two source-backed Earth/Moon values.
[[nodiscard]] inline DeuterosAmigaResearchChangedDisplayEon
advance_deuteros_amiga_research_changed_display_owned(const DeuterosAmigaResearchActionReturnEon& returned,
    std::uint64_t generation, std::uint64_t selection_sequence, std::uint64_t event_count,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    DeuterosAmigaResearchChangedDisplayEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!returned.accepted || !returned.cache_updated || returned.original_execution_observed
        || returned.stop_before_address != 0x20ae2
        || !returned.generation || returned.generation != generation || returned.generation != graphics.generation
        || !returned.selection_sequence || returned.selection_sequence != selection_sequence
        || !host_event_count || host_event_count != event_count || host_event_count != returned.host_event_count
        || (returned.value != 0x80000000U && returned.value != 0x80000001U)
        || returned.detail < 0xf0 || returned.detail > 0xf2)
        return reject("Deuteros Research changed display lacks its owned mode return");
    auto next = memory;
    // Keep effect IDs distinct from the ordinary selection-sequence path.
    const auto token = host_event_count | (std::uint64_t{1} << 63U);
    result.stream = deuteros_changed_mode_stream_detail::advance(returned.generation, token,
        returned.value, returned.detail, graphics, next);
    if (!result.stream.accepted) return reject(result.stream.error);
    result.text = advance_deuteros_amiga_training_packed_text(result.stream, graphics, next);
    if (!result.text.accepted) return reject(result.text.error);
    result.label = advance_deuteros_amiga_training_packed_label(result.text, graphics, next);
    if (!result.label.accepted) return reject(result.label.error);
    const auto wait = deuteros_training_input_wait_detail::advance(
        returned.generation, host_event_count, std::nullopt, host_event_count, next);
    if (!wait.accepted) return reject(wait.error);
    const auto& checkpoint = wait.checkpoint;
    result.input = {true, checkpoint.waiting_for_release, {}, returned.generation,
        returned.selection_sequence, host_event_count, checkpoint.stop_before_address, checkpoint.input_word};
    result.generation = returned.generation; result.selection_sequence = returned.selection_sequence;
    result.accepted = true; memory = std::move(next); return result;
}

[[nodiscard]] inline DeuterosAmigaResearchChangedDisplayEon
advance_deuteros_amiga_research_changed_display(const DeuterosAmigaResearchActionReturnEon& returned,
    const DeuterosAmigaResearchEntryEon& entry, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    if (!entry.accepted || entry.original_execution_observed) {
        DeuterosAmigaResearchChangedDisplayEon result;
        result.error = "Deuteros Research changed display lacks its owned entry";
        return result;
    }
    return advance_deuteros_amiga_research_changed_display_owned(returned, entry.generation,
        entry.selection_sequence, entry.host_event_count, graphics, host_event_count, memory);
}

[[nodiscard]] inline DeuterosAmigaResearchChangedDisplayEon
advance_deuteros_research_descriptor_changed_display(const DeuterosAmigaResearchActionReturnEon& returned,
    const DeuterosResearchDescriptorStatusTailEon& tail, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    if (!tail.accepted || !tail.comparison.accepted
        || tail.comparison.path != DeuterosResearchAfterNonePath::status_marker) {
        DeuterosAmigaResearchChangedDisplayEon result;
        result.error = "Deuteros Research changed display lacks its owned descriptor status";
        return result;
    }
    return advance_deuteros_amiga_research_changed_display_owned(returned, tail.generation,
        tail.selection_sequence, returned.host_event_count, graphics, host_event_count, memory);
}

} // namespace eon
