#pragma once

#include "engine/deuteros_amiga_training_slot_six_return_eon.hpp"

#include <cassert>

namespace eon::test {
// Run on a private copy of the live palette receipt and memory.
inline void check_deuteros_amiga_training_slot_six_return(
    const DeuterosAmigaTrainingSlotSixEonResult& action,
    const DeuterosAmigaTrainingSlotSixPaletteEonResult& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto bad = palette;
    ++bad.host_event_count;
    assert(!advance_deuteros_amiga_training_slot_six_return(action, bad, graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    bad = palette;
    bad.rgb4[0] ^= 1U;
    assert(!advance_deuteros_amiga_training_slot_six_return(action, bad, graphics, next).accepted);
    assert(next.checksum() == memory.checksum());
    const auto value = deuteros_action_button_detail::read(memory, 0x19d48, 1);
    const auto detail = deuteros_action_button_detail::read(memory, 0x19d1a, 1);
    assert(value && detail);
    const auto result = advance_deuteros_amiga_training_slot_six_return(action, palette, graphics, next);
    assert(result.accepted && result.eon_applied && !result.original_execution_observed
        && result.value == (0x80000000U | *value)
        && result.detail == 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U));
    assert(result.stop_before_address == (result.cache_updated ? 0x20ae2U : 0x2239eU));
    assert(deuteros_action_button_detail::read(next, 0x1be88, 4) == result.value
        && deuteros_action_button_detail::read(next, 0x1be8c, 4) == result.detail);
    if (result.cache_updated) {
        const auto before = next.checksum();
        assert(!advance_deuteros_amiga_training_slot_six_input(result, std::nullopt,
            result.host_event_count, next).accepted);
        assert(next.checksum() == before);
    } else {
        const auto input = advance_deuteros_amiga_training_slot_six_input(result, std::nullopt,
            result.host_event_count, next);
        assert(input.accepted && input.checkpoint.eon_applied
            && input.checkpoint.generation == result.generation);
    }
}
} // namespace eon::test
