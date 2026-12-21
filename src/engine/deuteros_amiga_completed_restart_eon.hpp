#pragma once

#include "engine/deuteros_amiga_research_turn_status_redraw_complete_eon.hpp"
#include "engine/deuteros_amiga_research_named_descriptor_status_eon.hpp"
#include "engine/deuteros_amiga_research_completed_detail_eon.hpp"

namespace eon {

struct DeuterosAmigaCompletedRestartEon {
    bool accepted = false;
    std::string error;
    DeuterosResearchDescriptorTextEon title;
    DeuterosResearchDescriptorServiceEon service;
    DeuterosResearchCompletedDetailEon completed;
    DeuterosResearchNamedTeamStatusEon named;
};

// $2534e stores the changed status and branches to $25298. Repaint the
// status bars before re-entering the selected descriptor at $252b8.
[[nodiscard]] inline DeuterosAmigaCompletedRestartEon
advance_deuteros_amiga_completed_restart(
    const DeuterosResearchNamedTeamStatusEon& previous,
    const DeuterosAmigaResearchStatusBlitEon& blit,
    std::uint32_t previous_displayed,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaCompletedRestartEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto progress = read(memory, 0x19dfe, 1);
    if (!previous.accepted || !previous.comparison.accepted
        || previous.comparison.path != DeuterosResearchAfterNonePath::restart_status
        || previous.comparison.stop_before_address != 0x25298
        || !blit.accepted || blit.generation != previous.generation
        || blit.selection_sequence != previous.selection_sequence || !progress
        || previous_displayed > 255U || previous_displayed == *progress)
        return reject("Deuteros completed Research restart lacks its owned comparison");
    // The comparison has already stored the new value at $19e01. The old
    // value is only needed to represent the taken branch for the scan.
    DeuterosResearchTurnStatusAfterLabelEon changed;
    changed.accepted = true;
    changed.status = *progress;
    changed.previous = previous_displayed;
    changed.stop_before_address = 0x25298;
    auto next = memory;
    const NativeRuntimeEffectScope scope("deuteros-completed-restart-"
        + std::to_string(previous.generation) + "-" + std::to_string(memory.revision()));
    const auto scan = advance_deuteros_research_turn_status_redraw(changed, next);
    const auto complete = complete_deuteros_research_turn_status_redraw(
        scan, graphics, next, static_cast<std::uint64_t>(next.revision()) + 1U);
    if (!complete.accepted) return reject(complete.error);
    if (complete.dispatch.stop_before_address != 0x252b8
        || complete.dispatch.record != blit.selected_record)
        return reject("Deuteros completed Research restart changed its descriptor");
    DeuterosAmigaResearchStatusReturnEon returned;
    returned.accepted = returned.eon_resolved = true;
    returned.generation = previous.generation;
    returned.selection_sequence = previous.selection_sequence;
    returned.selected_record = complete.dispatch.record;
    returned.stop_before_address = complete.dispatch.stop_before_address;
    const auto copied = advance_deuteros_amiga_research_status_blit_eon(returned, graphics, next);
    if (!copied.accepted) return reject(copied.error);
    const auto detail = advance_deuteros_research_descriptor_status_detail(copied, graphics, next);
    if (!detail.accepted) return reject(detail.error);
    const Translator translator;
    out.title = advance_deuteros_research_descriptor_text(detail, graphics, next, "en", translator);
    if (!out.title.accepted) return reject(out.title.error);
    out.service = advance_deuteros_research_descriptor_service(out.title, detail, graphics, next, "en", translator);
    if (!out.service.accepted) return reject(out.service.error);
    out.completed = advance_deuteros_research_completed_detail(out.service, graphics, next, "en", translator);
    if (!out.completed.accepted) return reject(out.completed.error);
    out.service.stop_before_address = out.completed.stop_before_address;
    out.service.cursor_after = read(next, 0x1f974, 4).value_or(0);
    out.named = advance_deuteros_research_named_descriptor_status(out.service, graphics, next, "en", translator);
    if (!out.named.accepted) return reject(out.named.error);
    out.accepted = true;
    memory = std::move(next);
    return out;
}

} // namespace eon
