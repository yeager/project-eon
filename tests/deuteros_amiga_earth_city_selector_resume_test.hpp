#pragma once

#include "engine/deuteros_amiga_earth_city_selector_resume_eon.hpp"

#include <cassert>

// Supply the actual released gate and hit-map result before consuming the
// selector branch. The private copy keeps the live host chain unchanged.
inline void test_deuteros_amiga_earth_city_selector_resume(
    const eon::DeuterosAmigaEarthCityInputGateEonResult& gate,
    const eon::DeuterosAmigaTitleHitSelectionOutcome& selection,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = gate;
    detached.eon_applied = false;
    assert(!advance_deuteros_amiga_earth_city_hover_highlight(
        detached, selection, graphics, private_memory).accepted);
    assert(!advance_deuteros_amiga_earth_city_selector_return(
        detached, selection, private_memory).accepted);
    assert(private_memory.checksum() == checksum);
    if (selection.selector_changed && selection.selector_identity) {
        const auto result = advance_deuteros_amiga_earth_city_hover_highlight(
            gate, selection, graphics, private_memory);
        assert(result.accepted && result.checkpoint.generation == gate.generation
            && result.checkpoint.selection_sequence == selection.sequence
            && result.checkpoint.eon_applied && !result.checkpoint.original_execution_observed);
    } else if (!selection.selector_changed) {
        const auto result = advance_deuteros_amiga_earth_city_selector_return(gate, selection, private_memory);
        assert(result.accepted && result.checkpoint.generation == gate.generation
            && result.checkpoint.eon_applied && !result.checkpoint.original_execution_observed);
    }
    assert(memory.checksum() == checksum);
}
