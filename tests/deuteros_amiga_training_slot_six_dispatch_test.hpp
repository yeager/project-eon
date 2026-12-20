#pragma once

#include "engine/deuteros_amiga_training_slot_six_dispatch_eon.hpp"

#include <cassert>

namespace eon::test {
// The host already ran dispatch with its owned graphics service. Verify its
// live receipts and replay the palette against the resulting owned memory.
inline void check_deuteros_amiga_training_slot_six_live(
    const DeuterosAmigaTrainingControlDispatchEonResult& dispatch,
    const DeuterosAmigaTrainingSlotSixEonResult& action,
    const DeuterosAmigaTrainingSlotSixPaletteEonResult& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    assert(dispatch.accepted && dispatch.dispatch.selector_index == 21
        && dispatch.dispatch.action_target == 0x241ea && action.accepted && palette.accepted);
    auto detached = action;
    detached.library_token++;
    assert(!advance_deuteros_amiga_training_slot_six_palette(detached, graphics, memory).accepted);
    const auto captured = advance_deuteros_amiga_training_slot_six_palette(action, graphics, memory);
    assert(captured.accepted && captured.rgb4 == palette.rgb4 && captured.viewport == 0x12e12
        && captured.stop_before_address == 0x24218);
}

// Supply the actual selection and button receipts from a live fixture.
inline void check_deuteros_amiga_training_slot_six_dispatch(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaTrainingControlHighlightEonResult& highlight,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaGraphicsEonCompatibilityService& graphics,
    const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto next_graphics = graphics;
    auto bad = button;
    bad.generation++;
    const auto rejected = advance_deuteros_amiga_training_slot_six_dispatch(selection, highlight, bad, next_graphics, next);
    assert(!rejected.accepted && next.checksum() == memory.checksum());
    const auto dispatch = advance_deuteros_amiga_training_slot_six_dispatch(selection, highlight, button, next_graphics, next);
    assert(dispatch.accepted && dispatch.dispatch.selector_index == 21 && dispatch.dispatch.action_target == 0x241ea
        && dispatch.dispatch.sequence == button.host_event_count);
    assert(dispatch.dispatch.mode_word == deuteros_action_button_detail::read(next, 0x3f77c, 2));
    assert(dispatch.dispatch.selected_row_address == (dispatch.dispatch.mode_word
        ? 0x3f7faU + (0x13U + dispatch.dispatch.mode_word) * 14U : 0U));
    auto wrong_mode = dispatch.dispatch;
    wrong_mode.mode_word = wrong_mode.mode_word == 1 ? 3 : 1;
    assert(!advance_deuteros_amiga_training_slot_six(button, wrong_mode, next_graphics.checkpoint(), next).accepted);
    const auto action = advance_deuteros_amiga_training_slot_six(button, dispatch.dispatch, next_graphics.checkpoint(), next);
    assert(action.accepted);
    const auto palette = advance_deuteros_amiga_training_slot_six_palette(action, next_graphics.checkpoint(), next);
    assert(palette.accepted && palette.eon_load_rgb4 && !palette.original_execution_observed
        && palette.viewport == 0x12e12 && palette.source == action.palette_source
        && palette.stop_before_address == 0x24218);
    auto detached = action;
    detached.library_token++;
    assert(!advance_deuteros_amiga_training_slot_six_palette(detached, next_graphics.checkpoint(), next).accepted);
}
} // namespace eon::test
