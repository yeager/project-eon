#pragma once

#include "engine/runtime_host.hpp"
#include "deuteros_amiga_action_resume_test.hpp"

#include <cassert>

// Exercise the real host's input edges and original-media-backed display.
inline void test_deuteros_amiga_action_wait(eon::RuntimeHost& host) {
    using namespace eon;
    const auto initial = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(initial && initial->native_callback_action_planar && initial->native_callback_action_wait);
    const auto& planar = *initial->native_callback_action_planar;
    const auto& waiting = *initial->native_callback_action_wait;
    assert(planar.eon_applied && !planar.original_execution_observed
        && planar.stop_before_address == 0x23f78 && planar.next_word == 1
        && waiting.eon_applied && !waiting.original_execution_observed
        && waiting.phase == DeuterosAmigaActionButtonPhase::waiting_release);
    const auto release = host.observe_deuteros_amiga_sdl_input_event({
        DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up, 0, 1, 0, 250, 150, false});
    assert(release.accepted && !release.title_hit_selection_boundary);
    const auto released = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(released && released->native_callback_action_wait
        && released->native_callback_action_wait->phase == DeuterosAmigaActionButtonPhase::waiting_press
        && released->native_callback_action_wait->stop_before_address == 0x23fb0);
    const auto press = host.observe_deuteros_amiga_sdl_input_event({
        DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down, 0, 1, 0x4000, 250, 150, false});
    if (!press.accepted || press.title_hit_selection_boundary)
        throw std::runtime_error("Deuteros action second press: "
            + press.title_hit_selection_boundary.value_or(press.error));
    const auto restored = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(restored && restored->native_callback_action_wait
        && restored->native_callback_action_wait->phase == DeuterosAmigaActionButtonPhase::restored
        && restored->native_callback_action_wait->stop_before_address == 0x23fc6
        && restored->native_callback_action_wait->restored_planar
        && restored->native_callback_action_wait->restored_planar->next_word == planar.prior_word);
    test_deuteros_amiga_action_resume(host);
}
