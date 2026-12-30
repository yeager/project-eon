#pragma once

#include "engine/deuteros_amiga_automatic_research_return_eon.hpp"
#include "engine/deuteros_amiga_released_training_call_eon.hpp"
#include "engine/deuteros_amiga_research_turn_delivery_eon.hpp"
#include "engine/deuteros_amiga_research_named_team_status_eon.hpp"
#include "engine/deuteros_amiga_research_marker_text_eon.hpp"
#include "engine/deuteros_amiga_research_marker_progress_eon.hpp"
#include "engine/deuteros_amiga_research_named_descriptor_status_eon.hpp"
#include "engine/deuteros_amiga_research_completed_detail_eon.hpp"

namespace eon {

struct DeuterosAmigaAutomaticNamedResearchEon : DeuterosAmigaAutomaticResearchReturnEon {
    DeuterosResearchNamedTeamStatusEon named;
    DeuterosResearchAfterNoneMarkerEon marker;
    DeuterosResearchMarkerTextEon first, second;
    DeuterosResearchMarkerProgressEon progress;
    DeuterosResearchMarkerSuffixTextEon suffix;
    DeuterosResearchDescriptorServiceEon descriptor;
    DeuterosResearchCompletedDetailEon completed;
};

// Follow the nonzero Research descriptor from $252f4 through its named
// team, progress marker and RTS. The caller remains the live Training turn.
[[nodiscard]] inline DeuterosAmigaAutomaticNamedResearchEon
advance_deuteros_amiga_automatic_named_research_impl(
    const DeuterosResearchTurnModeEntryEon& entry, const DeuterosResearchTurnTextPositionEon& position,
    const DeuterosResearchTurnColorEon& color, std::uint64_t generation, std::uint64_t event,
    bool caller_valid,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaAutomaticNamedResearchEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto team = read(memory, 0x19dfc, 2), item = read(memory, 0x19dff, 1);
    const auto progress = read(memory, 0x19dfe, 1);
    if (!caller_valid || !generation || !event || generation != graphics.generation
        || !entry.accepted || entry.original_execution_observed || entry.status_pointer != 0x19dfc
        || !position.accepted || position.original_execution_observed || position.stop_before_address != 0x252ea
        || !color.accepted || color.original_execution_observed || color.stop_before_address != 0x252f4
        || !team || (*team != 1 && *team != 2) || !item || !progress
        || !matches(memory, 0x252f4, 0x40, "cb2f39592ba4713063df05a7e96cd1fc9470346f5f3ecda27c97545407e67458"))
        return reject("Deuteros automatic named Research lacks its owned caller or descriptor");
    auto next = memory;
    const Translator translator;
    const auto previous = read(next, 0x19e01, 1);
    if (!previous) return reject("Deuteros automatic named Research cached status is unowned");
    auto named = render_deuteros_research_named_team_status(generation, event,
        *item, *progress, graphics, next, "en", translator);
    if (!named.accepted) return reject(named.error);
    if (named.comparison.path == DeuterosResearchAfterNonePath::restart_status) {
        DeuterosResearchTurnStatusAfterLabelEon changed;
        changed.accepted = true;
        changed.status = *progress;
        changed.previous = *previous;
        changed.stop_before_address = 0x25298;
        const auto scan = advance_deuteros_research_turn_status_redraw(changed, next);
        const auto complete = complete_deuteros_research_turn_status_redraw(scan, graphics, next,
            static_cast<std::uint64_t>(next.revision()) + 1U);
        if (!complete.accepted) return reject(complete.error);
        if (complete.dispatch.stop_before_address != 0x252b8 || complete.dispatch.selected != *item)
            return reject("Deuteros automatic named Research redraw lost its selected descriptor");
        DeuterosAmigaResearchStatusReturnEon returned;
        returned.accepted = returned.eon_resolved = true;
        returned.generation = generation;
        returned.selection_sequence = event;
        returned.selected_record = complete.dispatch.record;
        returned.stop_before_address = complete.dispatch.stop_before_address;
        const auto blit = advance_deuteros_amiga_research_status_blit_eon(returned, graphics, next);
        if (!blit.accepted) return reject(blit.error);
        const auto detail = advance_deuteros_research_descriptor_status_detail(blit, graphics, next);
        if (!detail.accepted) return reject(detail.error);
        const auto title = advance_deuteros_research_descriptor_text(detail, graphics, next, "en", translator);
        if (!title.accepted) return reject("title: " + title.error);
        auto descriptor = advance_deuteros_research_descriptor_service(title, detail, graphics, next, "en", translator);
        if (!descriptor.accepted) return reject("descriptor: " + descriptor.error);
        out.descriptor = descriptor;
        if (descriptor.stop_before_address == 0x25410) {
            const auto completed = advance_deuteros_research_completed_detail(descriptor, graphics, next, "en", translator);
            if (!completed.accepted) return reject("completed: " + completed.error);
            out.completed = completed;
            descriptor.stop_before_address = completed.stop_before_address;
            descriptor.cursor_after = read(next, 0x1f974, 4).value_or(0);
        }
        named = advance_deuteros_research_named_descriptor_status(descriptor, graphics, next, "en", translator);
        if (!named.accepted) return reject("named: " + named.error);
    }
    if (named.comparison.path == DeuterosResearchAfterNonePath::return_to_caller) {
        if (!matches(next, 0x25372, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
            || !matches(next, 0x23e3e, 8, "0dd6d6106d9375a88bb7b81a3522f0213cc4771bc13a5402695dcf9833b4847a"))
            return reject("Deuteros automatic named Research lacks its RTS");
        out.accepted = true; out.stop_before_address = 0x23e40; out.named = named;
        memory = std::move(next);
        return out;
    }
    if (named.comparison.path != DeuterosResearchAfterNonePath::status_marker)
        return reject("Deuteros automatic named Research requires an unmodeled status path");
    const auto marker = advance_deuteros_research_after_none_marker(named.comparison, graphics, next);
    if (!marker.accepted) return reject(marker.error);
    const auto first = advance_deuteros_research_marker_text(marker, nullptr, graphics, next, "en", translator);
    if (!first.accepted) return reject(first.error);
    const auto second = advance_deuteros_research_marker_text(marker, &first, graphics, next, "en", translator);
    if (!second.accepted) return reject(second.error);
    const auto number = advance_deuteros_research_marker_progress(second, graphics, next);
    if (!number.accepted) return reject(number.error);
    const auto suffix = advance_deuteros_research_marker_suffix_text(number, graphics, next, "en", translator);
    if (!suffix.accepted) return reject(suffix.error);
    if (suffix.stop_before_address != 0x253ac || read(next, 0x1f974, 4) != suffix.cursor_after
        || read(next, 0x1f98c, 1) != 0 || !matches(next, 0x253ac, 2,
            "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(next, 0x23e3e, 8, "0dd6d6106d9375a88bb7b81a3522f0213cc4771bc13a5402695dcf9833b4847a"))
        return reject("Deuteros automatic named Research lacks its owned return");
    out.accepted = true; out.stop_before_address = 0x23e40;
    out.named = named; out.marker = marker; out.first = first;
    out.second = second; out.progress = number; out.suffix = suffix;
    memory = std::move(next);
    return out;
}

[[nodiscard]] inline DeuterosAmigaAutomaticNamedResearchEon
advance_deuteros_amiga_automatic_named_research(
    const DeuterosResearchTurnModeEntryEon& entry, const DeuterosResearchTurnTextPositionEon& position,
    const DeuterosResearchTurnColorEon& color, const DeuterosAmigaReleasedTrainingCallEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return advance_deuteros_amiga_automatic_named_research_impl(entry, position, color,
        call.generation, call.host_event_count, deuteros_released_training_call_valid(call), graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaAutomaticNamedResearchEon
advance_deuteros_amiga_automatic_named_research(
    const DeuterosResearchTurnModeEntryEon& entry, const DeuterosResearchTurnTextPositionEon& position,
    const DeuterosResearchTurnColorEon& color, const DeuterosAmigaResearchTurnDeliveryEon& delivery,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    const bool valid = delivery.accepted && !delivery.original_execution_observed
        && delivery.stop_before_address == 0x23cda;
    return advance_deuteros_amiga_automatic_named_research_impl(entry, position, color,
        delivery.generation, delivery.caller_event, valid, graphics, memory);
}

} // namespace eon
