#pragma once

#include "engine/deuteros_amiga_training_slot_six_eon.hpp"

#include <cassert>

namespace eon::test {
// Call after a source-admitted slot-six dispatch. No synthetic OS return.
inline void check_deuteros_amiga_training_slot_six(
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto bad = dispatch;
    ++bad.selector_index;
    assert(!advance_deuteros_amiga_training_slot_six(button, bad, graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    const auto before = deuteros_action_button_detail::read(memory, 0x241e8, 1);
    const auto result = advance_deuteros_amiga_training_slot_six(button, dispatch, graphics, next);
    assert(before && result.accepted && result.eon_applied && !result.original_execution_observed);
    assert(result.toggle_before == *before && result.toggle_after == (*before ^ 1U)
        && result.palette_source == (result.toggle_after ? 0x1ed4cU : 0x1ed24U)
        && result.viewport == 0x12e12 && result.color_count == 5
        && result.call_address == 0x24214 && result.return_address == 0x24218
        && result.stop_before_address == result.call_address
        && deuteros_action_button_detail::read(next, 0x241e8, 1) == result.toggle_after);
}
} // namespace eon::test
