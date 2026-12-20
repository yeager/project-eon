#pragma once

#include "engine/deuteros_amiga_research_pause_return_eon.hpp"
#include "engine/deuteros_amiga_title_clock_status_eon.hpp"

namespace eon {

struct DeuterosResearchIdleClockResumeEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    DeuterosAmigaResearchSelectorEon selection;
    DeuterosAmigaResearchHoverLoopEon loop;
    DeuterosAmigaResearchPauseReturnEon pause;
};

// After a real VBL rollover, the main loop can revisit $40574 with
// neither mouse button held. Re-evaluate the owned hit map at the existing
// pointer before taking $4057a -> $23e4e -> $22bb4.
[[nodiscard]] inline DeuterosResearchIdleClockResumeEon resume_deuteros_research_idle_clock(
    const DeuterosAmigaTitleClockStatusEonResult& clock,
    const DeuterosAmigaResearchHoverLoopEon& loop, const DeuterosAmigaResearchSelectorEon& selected,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchIdleClockResumeEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto& last = hit.last_selection_outcome();
    const auto input = read(memory, 0x1ffd4, 2);
    if (!clock.accepted || !clock.eon_applied || clock.original_execution_observed
        || clock.paused || !clock.period_wrapped || !clock.generation || !clock.pulse
        || !loop.accepted || !loop.queue_empty || loop.stop_before_address != 0x40574
        || !selected.accepted || !selected.host_event_count || !selected.selection.sequence
        || loop.generation != clock.generation || selected.generation != clock.generation
        || loop.selection_sequence != selected.selection.sequence
        || loop.host_event_count != selected.host_event_count || hit.generation() != clock.generation
        || !last || *last != selected.selection || !input || (*input & 3U)
        || read(memory, 0x1ffc8, 2) != selected.selection.mouse_x
        || read(memory, 0x1ffce, 2) != selected.selection.mouse_y
        || read(memory, 0x20291, 1) != 1 || read(memory, 0x137f6, 1) != 0
        || read(memory, 0x20278, 4) != clock.counter_after
        || !matches(memory, 0x222c0, 0xc, "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")
        || !matches(memory, 0x4057a, 6, "48d0a637aaa17ddf862d546ff8a31c28686b96322b55e7287edba6525bb5bcf0")
        || !matches(memory, 0x23e4e, 0xe, "3a2a425355d3646950f226a7e75ba5be922d3912f0a0503c9ff20bad089af4c1"))
        return reject("Deuteros idle clock resume lacks its owned rollover and idle UI loop");

    auto next = memory;
    auto next_hit = hit;
    const auto hit_result = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0,
        profile, stage, destination, next);
    if (!hit_result.accepted || !hit_result.outcome || hit_result.outcome->selector_changed)
        return reject("Deuteros idle clock resume requires an unchanged owned hit");
    out.selection = {true, {}, clock.generation, selected.host_event_count,
        selected.selection.sequence, *hit_result.outcome};
    auto returned = advance_deuteros_amiga_research_selector_return(out.selection, next);
    if (!returned.accepted || returned.checkpoint.stop_before_address != 0x22bbc)
        return reject("Deuteros idle clock resume did not reach the pause service");
    out.pause = advance_deuteros_amiga_research_pause_return(out.selection, returned.checkpoint, next);
    if (!out.pause.accepted) return reject(out.pause.error);
    returned = advance_deuteros_amiga_research_selector_return(out.selection, next);
    if (!returned.accepted) return reject(returned.error);
    out.loop = advance_deuteros_amiga_research_hover_loop_after_return(out.selection, returned.checkpoint, next);
    if (!out.loop.accepted) return reject(out.loop.error);
    memory = std::move(next); hit = std::move(next_hit);
    out.accepted = true;
    return out;
}

} // namespace eon
