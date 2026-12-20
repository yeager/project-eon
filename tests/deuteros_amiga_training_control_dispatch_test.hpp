#pragma once

#include "engine/deuteros_amiga_training_control_dispatch_eon.hpp"
#include "engine/deuteros_amiga_training_adjustment_eon.hpp"

#include <cassert>

// Use a real changed selection and the live graphics checkpoint. The private
// replay leaves the host display and input state untouched.
inline void test_deuteros_amiga_training_control_highlight(
    const eon::DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    auto private_memory = memory;
    const auto rendered = advance_deuteros_amiga_training_control_highlight(selection, graphics, private_memory);
    if (!rendered.accepted) throw std::runtime_error(rendered.error);
    assert(rendered.eon_rendered && !rendered.original_execution_observed);
    assert(rendered.glyph_count == (selection.hit.slot == 0 ? 14U : 7U));
    assert(rendered.source == (selection.hit.slot == 0 ? 0x1c98bU : 0x1c99aU));
    assert(deuteros_action_button_detail::read(private_memory, 0x1f974, 4) == rendered.cursor_after);
    assert(!advance_deuteros_amiga_training_adjustment({}, {}, {}, private_memory).accepted);
}
