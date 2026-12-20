#pragma once

#include "engine/deuteros_amiga_training_no_change_graphics_eon.hpp"

#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_training_no_change_graphics(
    const DeuterosAmigaActionInputReturnEonCheckpoint& pending,
    const DeuterosAmigaTrainingNoChangeReturn& returned, const DeuterosAmigaTrainingNoChangeMode& mode,
    const DeuterosAmigaGraphicsEonCompatibilityService& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto next_graphics = graphics;
    auto stale = returned;
    ++stale.generation;
    assert(!advance_deuteros_amiga_training_no_change_graphics_return(
        pending, stale, mode, next_graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    const auto result = advance_deuteros_amiga_training_no_change_graphics_return(
        pending, returned, mode, next_graphics, next);
    if (pending.stop_before_address != 0x20238) {
        assert(!result.accepted && next.checksum() == memory.checksum());
        return;
    }
    assert(result.accepted && result.eon_sprite_updated && !result.original_graphics_return_observed
        && result.resumed.host_event_count == pending.host_event_count
        && result.resumed.stop_before_address == ((pending.input_word & 2U) ? 0x223bcU : 0x223f0U)
        && deuteros_action_button_detail::read(next, 0x1ffd8, 1) == 1
        && deuteros_action_button_detail::read(next, 0x222be, 1) == 0);
}
} // namespace eon::test
