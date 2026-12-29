#pragma once

#include "engine/deuteros_amiga_shuttle_outer_loop_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosShuttleReentryEon {
    bool accepted=false;
    std::string error;
    std::uint64_t generation=0, event_count=0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

// $40574 calls $222c0, which enters $223f0 when the live button
// word is clear. Motion supplies coordinates through the host mapping.
// A release consumes the coordinates already owned by that mapping.
[[nodiscard]] inline DeuterosShuttleReentryEon advance_shuttle_reentry_eon(
    const DeuterosShuttleInputReturnEon& loop,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> stage, std::uint32_t destination,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Kind=DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition=DeuterosAmigaInputDeviceEonHostEventDisposition;
    DeuterosShuttleReentryEon out;
    const bool motion=event.kind==Kind::mouse_motion;
    const bool release=event.kind==Kind::mouse_button_up && event.mouse_button==1;
    const auto word=read(memory,0x1ffd4,2);
    if (!loop.accepted || !loop.generation || !loop.event_count || loop.stop_before!=0x40574
        || loop.waiting_for_release || loop.graphics_pending || hit.generation()!=loop.generation
        || !input.accepted || input.checkpoint.generation!=loop.generation
        || input.checkpoint.host_event_count<loop.event_count
        || (motion && input.checkpoint.host_event_count==loop.event_count) || event.repeated
        || (!motion && !release) || !word || (*word&3U)
        || (motion && (event.mouse_x>=320 || event.mouse_y>=200
            || input.checkpoint.last_event_code!=std::optional<std::uint16_t>{0xff}
            || input.checkpoint.last_mouse_x!=std::optional{event.mouse_x}
            || input.checkpoint.last_mouse_y!=std::optional{event.mouse_y}))
        || (release && (input.disposition!=Disposition::wrote_rawmouse_state
            || input.checkpoint.last_event_code!=std::optional<std::uint16_t>{0xe8}))
        || !matches(memory,0x40574,12,"0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory,0x222c0,12,"bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")
        || !matches(memory,0x223f0,0x370,DeuterosAmigaTitleHitSelectionEonCompatibilityService::selector_sha256)) {
        out.error="Deuteros Shuttle reentry lacks its owned loop, input or selector";
        return out;
    }
    auto next=memory;
    auto next_hit=hit;
    if (motion) {
        const auto mapped=next.apply({"deuteros-shuttle-reentry-pointer-"
            +std::to_string(loop.generation)+"-"+std::to_string(input.checkpoint.host_event_count),true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1ffc8},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian,event.mouse_x},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1ffce},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian,event.mouse_y}}});
        if (!mapped.accepted) { out.error=mapped.error; return out; }
    }
    const auto x=read(next,0x1ffc8,2), y=read(next,0x1ffce,2);
    if (!x || !y || *x>=320 || *y>=200) {
        out.error="Deuteros Shuttle reentry coordinates are unowned";
        return out;
    }
    const auto selected=next_hit.advance(next_hit.last_sequence()+1U,0x223f0,
        profile,stage,destination,next);
    if (!selected.accepted || !selected.outcome) { out.error=selected.error; return out; }
    out.generation=loop.generation;
    out.event_count=input.checkpoint.host_event_count;
    out.selection=*selected.outcome;
    out.accepted=true;
    memory=std::move(next);
    hit=std::move(next_hit);
    return out;
}

} // namespace eon
