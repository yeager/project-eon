#pragma once

#include "engine/deuteros_amiga_training_adjustment_release_eon.hpp"
#include "engine/deuteros_amiga_training_packed_label_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingAdjustmentChangedModeEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    DeuterosAmigaChangedModeStreamEonResult stream;
    DeuterosAmigaTrainingPackedTextEonResult text;
    DeuterosAmigaPackedLabelEonResult label;
};

// The existing packed-text renderer admits only index $80000000.
// Other changed mode values remain at $20ae2 until their streams are proven.
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentChangedModeEonResult
advance_deuteros_amiga_training_adjustment_changed_mode(
    const DeuterosAmigaTrainingAdjustmentReleaseEonResult& release,
    const DeuterosAmigaTrainingAdjustmentResumeEonResult& mode,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaTrainingAdjustmentChangedModeEonResult result;
    if (!release.accepted || !release.eon_applied || release.original_execution_observed
        || release.stop_before_address != 0x22390 || !mode.accepted || !mode.cache_updated
        || mode.original_execution_observed || mode.stop_before_address != 0x20ae2
        || !graphics.generation || release.generation != graphics.generation
        || mode.generation != release.generation || !release.host_event_count
        || mode.host_event_count != release.host_event_count
        || (mode.value != 0x80000000U && mode.value != 0x80000001U)
        || release.host_event_count >= (std::uint64_t{1} << 63U)) {
        result.error = "Training changed mode lacks its owned release or supported text index";
        return result;
    }
    // Reserve the high bit for this release-scoped effect identity. It is an
    // Eon batch key, not a title selection sequence or an original register.
    const auto effect_sequence = release.host_event_count | (std::uint64_t{1} << 63U);
    auto next = memory;
    result.stream = deuteros_changed_mode_stream_detail::advance(mode.generation, effect_sequence,
        mode.value, mode.detail, graphics, next);
    if (!result.stream.accepted) { result.error = result.stream.error; return result; }
    result.text = advance_deuteros_amiga_training_packed_text(result.stream, graphics, next);
    if (!result.text.accepted) { result.error = result.text.error; return result; }
    result.label = advance_deuteros_amiga_training_packed_label(result.text, graphics, next);
    if (!result.label.accepted) { result.error = result.label.error; return result; }
    result.generation = release.generation;
    result.host_event_count = release.host_event_count;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_training_adjustment_changed_input(
    const DeuterosAmigaTrainingAdjustmentChangedModeEonResult& previous,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    const std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    if (!previous.accepted || !previous.generation || !previous.host_event_count
        || !previous.label.accepted || !previous.label.eon_rendered
        || previous.label.original_execution_observed || previous.label.generation != previous.generation
        || previous.label.stop_before_address != 0x1f3e0
        || deuteros_action_button_detail::read(memory, 0x1f974, 4) != previous.label.cursor_after) {
        DeuterosAmigaActionInputReturnEonResult result;
        result.error = "Training changed input lacks its owned label"; return result;
    }
    return deuteros_training_input_wait_detail::advance(previous.generation, previous.host_event_count,
        waiting, host_event_count, memory);
}

} // namespace eon
