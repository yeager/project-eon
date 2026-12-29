#pragma once

#include "engine/deuteros_amiga_shuttle_reentry_eon.hpp"
#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"

namespace eon {

struct DeuterosShuttleReentryClickEon {
    bool accepted=false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
};

// A motion can change the selector before the following press. The
// highlight is owned by the caller; dispatch uses the actual last hit.
[[nodiscard]] inline DeuterosShuttleReentryClickEon advance_shuttle_reentry_click_eon(
    const DeuterosShuttleReentryEon& selected,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t destination,
    NativeRuntimeMemory& memory, DeuterosAmigaGraphicsEonCompatibilityService& graphics) {
    using namespace deuteros_action_button_detail;
    using Kind=DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition=DeuterosAmigaInputDeviceEonHostEventDisposition;
    DeuterosShuttleReentryClickEon out;
    const auto& prior=hit.last_selection_outcome();
    const auto& selection=selected.selection;
    if (!selected.accepted || !selected.generation || !selected.event_count
        || selected.generation!=hit.generation() || selected.generation!=graphics.checkpoint().generation
        || !prior || *prior!=selection || !input.accepted
        || input.checkpoint.generation!=selected.generation
        || input.checkpoint.host_event_count<=selected.event_count
        || input.disposition!=Disposition::wrote_rawmouse_state
        || input.checkpoint.last_event_code!=std::optional<std::uint16_t>{0x68}
        || event.kind!=Kind::mouse_button_down || event.mouse_button!=1 || event.repeated
        || read(memory,0x1ffc8,2)!=selection.mouse_x || read(memory,0x1ffce,2)!=selection.mouse_y
        || !matches(memory,0x40574,12,"0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory,0x222c0,12,"bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")) {
        out.error="Deuteros Shuttle reentry click lacks its owned selector or press";
        return out;
    }
    auto next=memory;
    auto next_hit=hit;
    auto next_graphics=graphics;
    const auto button=advance_deuteros_amiga_callback_button_prefix_owned(
        selected.generation,0x222cc,input.checkpoint.host_event_count,next);
    if (!button.accepted || button.checkpoint.stop_before_address!=0x22354
        || button.checkpoint.pointer_x!=selection.mouse_x || button.checkpoint.pointer_y!=selection.mouse_y) {
        out.error=button.accepted ? "Deuteros Shuttle press reached a different input branch" : button.error;
        return out;
    }
    const auto dispatch=next_hit.advance_pre_dispatch(selection.sequence,selection,profile,
        stage,destination,next,&next_graphics);
    if (!dispatch.accepted || !dispatch.outcome) { out.error=dispatch.error; return out; }
    out.button=button.checkpoint;
    out.dispatch=*dispatch.outcome;
    out.accepted=true;
    memory=std::move(next);
    hit=std::move(next_hit);
    graphics=std::move(next_graphics);
    return out;
}

} // namespace eon
