#pragma once

#include "engine/deuteros_amiga_training_adjustment_release_eon.hpp"

#include <cassert>

namespace eon::test {

// Call at the live release boundary, after the input device owns the event.
inline void check_deuteros_amiga_training_adjustment_release(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTrainingAdjustmentRedrawEonResult& redraw,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& device, const NativeRuntimeMemory& memory) {
    const auto checksum = memory.checksum();
    auto invalid = device;
    invalid.checkpoint.host_event_count = redraw.host_event_count;
    assert(!advance_deuteros_amiga_training_adjustment_release(selection, button, dispatch,
        redraw, event, invalid, memory).accepted);
    auto wrong_event = event;
    wrong_event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down;
    assert(!advance_deuteros_amiga_training_adjustment_release(selection, button, dispatch,
        redraw, wrong_event, device, memory).accepted);
    const auto result = advance_deuteros_amiga_training_adjustment_release(selection, button, dispatch,
        redraw, event, device, memory);
    assert(result.accepted && result.eon_applied && !result.original_execution_observed
        && result.generation == selection.generation && result.host_event_count == device.checkpoint.host_event_count
        && result.stop_before_address == 0x22390
        && result.return_site == (selection.hit.target == 0x242fa ? 0x24334U : 0x24392U)
        && result.redraw_pulse == redraw.repeat_pulse && memory.checksum() == checksum);
}

// This continuation can be checked on a private copy after the release
// receipt. The caller must supply the actual graphics checkpoint.
inline void check_deuteros_amiga_training_adjustment_resume(
    const DeuterosAmigaTrainingAdjustmentReleaseEonResult& release,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto stale = release;
    ++stale.generation;
    assert(!advance_deuteros_amiga_training_adjustment_resume(stale, graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    const auto mode = advance_deuteros_amiga_training_adjustment_resume(release, graphics, next);
    assert(mode.accepted && mode.generation == release.generation
        && mode.host_event_count == release.host_event_count);
    if (!mode.cache_updated) {
        const auto input = advance_deuteros_amiga_training_adjustment_input(mode, std::nullopt,
            release.host_event_count, next);
        assert(input.accepted);
        if (input.checkpoint.input_word & 3U) assert(input.checkpoint.waiting_for_release);
    } else assert(mode.stop_before_address == 0x20ae2);
}

} // namespace eon::test
