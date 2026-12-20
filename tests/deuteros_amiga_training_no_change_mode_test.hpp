#pragma once

#include "engine/deuteros_amiga_training_no_change_mode_eon.hpp"

#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_training_no_change_mode(
    const DeuterosAmigaTrainingNoChangeReturn& returned,
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto stale = returned;
    ++stale.generation;
    assert(!advance_deuteros_amiga_training_no_change_mode(stale, selection, graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    const auto value = deuteros_action_button_detail::read(memory, 0x19d48, 1);
    const auto detail = deuteros_action_button_detail::read(memory, 0x19d1a, 1);
    const auto result = advance_deuteros_amiga_training_no_change_mode(returned, selection, graphics, next);
    assert(result.accepted && value && detail && result.value == (0x80000000U | *value)
        && result.detail == 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U)
        && result.stop_before_address == (result.cache_updated ? 0x20ae2U : 0x2239eU));
}
} // namespace eon::test
