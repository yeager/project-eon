#pragma once

#include "engine/runtime_host.hpp"
#include "deuteros_amiga_shuttle_repeat_state_test.hpp"
#include <memory>
#include <stdexcept>

namespace eon::test {

// Continue the already returned Time callback into the Shuttle action.
inline void check_deuteros_shuttle_after_time(RuntimeHost& host, std::uint64_t generation) {
    using Kind=DeuterosAmigaInputDeviceEonHostEventKind;
    const auto send=[&](Kind kind) {
        const auto result=host.observe_deuteros_amiga_sdl_input_event({kind,0,
            static_cast<std::uint8_t>(kind==Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind==Kind::mouse_button_down ? 0x4000 : 0),80,16,false});
        if (!result.accepted || result.title_hit_selection_boundary)
            throw std::runtime_error("Deuteros Shuttle after Time: "
                +result.title_hit_selection_boundary.value_or(result.error));
    };
    const auto before_memory=host.native_runtime_memory_checkpoint();
    if (!before_memory) throw std::runtime_error("Deuteros Shuttle repeat memory unavailable");
    const auto before=deuteros_shuttle_repeat_state(*before_memory);
    send(Kind::mouse_motion);
    send(Kind::mouse_button_down);
    const auto snapshot=[&] {
        auto value=host.deuteros_amiga_title_dependency_chain_checkpoint();
        return value ? std::make_unique<DeuterosAmigaTitleDependencyChainCheckpoint>(std::move(*value))
                     : std::unique_ptr<DeuterosAmigaTitleDependencyChainCheckpoint>{};
    };
    auto state=snapshot();
    if (!state || !state->native_earth_city_click
        || state->native_earth_city_click->dispatch.action_target!=0x30118)
        throw std::runtime_error("Deuteros Shuttle action did not reenter after Time");
    send(Kind::mouse_button_up);
    bool returned=false;
    for (unsigned pulse=0;pulse<64;++pulse) {
        const auto tick=host.tick_deuteros_amiga_vblank(generation);
        if (tick.status!=DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros Shuttle reentry VBL: "+tick.error);
        state=snapshot();
        if (state && state->native_earth_city_click) {
            const auto stop=state->native_earth_city_click->dispatch.stop_before_address;
            returned=stop==0x40574 || stop==0x405d0 || stop==0x40638 || stop==0x1f3ea;
            if (returned) break;
        }
    }
    if (!returned)
        throw std::runtime_error("Deuteros Shuttle reentry did not advance its callback");
    const auto after_memory=host.native_runtime_memory_checkpoint();
    if (!after_memory) throw std::runtime_error("Deuteros Shuttle repeat result unavailable");
    check_deuteros_shuttle_repeat_state(before,*after_memory);

    // Continue through the title selector after the repeated Shuttle action.
    // A callback stop alone does not establish that the next action is usable.
    const auto select_time=[&](Kind kind) {
        const auto result=host.observe_deuteros_amiga_sdl_input_event({kind,0,
            static_cast<std::uint8_t>(kind==Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind==Kind::mouse_button_down ? 0x4000 : 0),32,24,false});
        if (!result.accepted || result.title_hit_selection_boundary)
            throw std::runtime_error("Deuteros Shuttle to Time: "
                +result.title_hit_selection_boundary.value_or(result.error));
    };
    select_time(Kind::mouse_motion);
    state=snapshot();
    if (!state || !state->native_earth_city_released_selector
        || state->native_earth_city_released_selector->selection.selector_index!=1)
        throw std::runtime_error("Repeated Shuttle did not select Time");
    select_time(Kind::mouse_button_down);
    state=snapshot();
    if (!state || !state->native_callback_action_wait
        || state->native_callback_action_wait->phase!=DeuterosAmigaActionButtonPhase::waiting_release)
        throw std::runtime_error("Repeated Shuttle did not start Time");
    select_time(Kind::mouse_button_up);
}

} // namespace eon::test
