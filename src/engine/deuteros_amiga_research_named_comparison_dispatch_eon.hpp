#pragma once

#include "engine/deuteros_amiga_research_named_team_status_eon.hpp"
#include "engine/deuteros_amiga_research_turn_status_redraw_complete_eon.hpp"
#include "engine/deuteros_amiga_research_after_none_marker_eon.hpp"
#include "engine/deuteros_amiga_research_marker_text_eon.hpp"
#include "engine/deuteros_amiga_research_marker_progress_eon.hpp"
#include "engine/deuteros_amiga_research_marker_suffix_text_eon.hpp"
#include "engine/deuteros_amiga_research_named_descriptor_status_eon.hpp"
#include "engine/deuteros_amiga_research_completed_detail_eon.hpp"

namespace eon {

struct DeuterosNamedResearchComparisonDispatchEon {
    bool accepted = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
    std::optional<DeuterosResearchTurnRedrawCompleteEon> redraw;
    std::optional<DeuterosResearchDescriptorServiceEon> descriptor;
    std::optional<DeuterosResearchCompletedDetailEon> completed;
    std::optional<DeuterosResearchNamedTeamStatusEon> final_named;
    std::optional<DeuterosResearchAfterNoneMarkerEon> marker;
    std::optional<DeuterosResearchMarkerTextEon> first, second;
    std::optional<DeuterosResearchMarkerProgressEon> progress;
    std::optional<DeuterosResearchMarkerSuffixTextEon> suffix;
};

// Named and unassigned status share the comparison at $2534e. The named
// renderer has already performed its cache store before producing this receipt.
[[nodiscard]] inline DeuterosNamedResearchComparisonDispatchEon
advance_deuteros_named_research_comparison(
    const DeuterosResearchNamedTeamStatusEon& named,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosNamedResearchComparisonDispatchEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    auto current=named;
    const auto& comparison = current.comparison;
    if (!named.accepted || !comparison.accepted || !named.generation
        || named.generation != graphics.generation || !named.selection_sequence
        || comparison.generation != named.generation || comparison.selection_sequence != named.selection_sequence
        || (named.team != 1 && named.team != 2) || read(memory,0x19dfc,2) != named.team
        || comparison.status_pointer != 0x19dfc || read(memory,0x19d24,4) != 0x19dfc
        || !matches(memory,0x2534e,0x26,"461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return reject("Named Research comparison lacks its owned caller");
    const auto progress=read(memory,0x19dfe,1), cached=read(memory,0x19e01,1);
    if (!progress || !cached || *progress != *cached)
        return reject("Named Research comparison lacks its updated cache");
    auto next=memory;
    for (unsigned iteration=0; iteration<4; ++iteration) {
    const auto live_progress=read(next,0x19dfe,1), live_cached=read(next,0x19e01,1);
    if (!live_progress || !live_cached || *live_progress != *live_cached)
        return reject("Named Research redraw cache differs");
    const auto progress=live_progress;
    out.stop_before_address=comparison.stop_before_address;
    if (comparison.path == DeuterosResearchAfterNonePath::restart_status) {
        if (comparison.stop_before_address != 0x25298)
            return reject("Named Research restart address differs");
        DeuterosResearchTurnStatusAfterLabelEon status;
        status.accepted=true; status.status=*progress; status.previous=current.previous_progress;
        status.stop_before_address=0x25298;
        const auto scan=advance_deuteros_research_turn_status_redraw(status,next);
        auto complete=complete_deuteros_research_turn_status_redraw(scan,graphics,next,
            static_cast<std::uint64_t>(next.revision())+1U);
        if (!complete.accepted) return reject(complete.error);
        out.stop_before_address=complete.dispatch.stop_before_address;
        out.redraw=complete;
        if (complete.dispatch.stop_before_address == 0x252c6 && !complete.dispatch.selected) {
            DeuterosAmigaResearchStatusReturnEon returned;
            returned.accepted=returned.eon_resolved=true;
            returned.generation=current.generation; returned.selection_sequence=current.selection_sequence;
            returned.rendered_bars=complete.rendered_bars;
            returned.stop_before_address=0x252c6;
            const auto zero=advance_deuteros_amiga_research_status_zero_return_eon(returned,graphics,next);
            if (!zero.accepted) return reject(zero.error);
            current=advance_deuteros_research_named_team_status(zero,graphics,next,language,translator,
                "-redraw-" + std::to_string(iteration));
            if (!current.accepted) return reject(current.error);
            out.final_named=current;
            continue;
        }
        if (complete.dispatch.stop_before_address != 0x252b8 || !complete.dispatch.selected)
            return reject("Named Research redraw has no selected descriptor");
        DeuterosAmigaResearchStatusReturnEon returned;
        returned.accepted=returned.eon_resolved=true;
        returned.generation=current.generation; returned.selection_sequence=current.selection_sequence;
        returned.rendered_bars=complete.rendered_bars;
        returned.selected_record=complete.dispatch.record;
        returned.stop_before_address=complete.dispatch.stop_before_address;
        const auto blit=advance_deuteros_amiga_research_status_blit_eon(returned,graphics,next);
        const auto detail=advance_deuteros_research_descriptor_status_detail(blit,graphics,next);
        const auto title=advance_deuteros_research_descriptor_text(detail,graphics,next,language,translator);
        auto descriptor=advance_deuteros_research_descriptor_service(title,detail,graphics,next,language,translator);
        if (!descriptor.accepted) return reject("Named Research redraw descriptor failed: "+descriptor.error);
        out.descriptor=descriptor;
        if (descriptor.stop_before_address == 0x25410) {
            const auto completed=advance_deuteros_research_completed_detail(descriptor,graphics,next,language,translator);
            if (!completed.accepted) return reject(completed.error);
            out.completed=completed;
            descriptor.stop_before_address=completed.stop_before_address;
            descriptor.cursor_after=read(next,0x1f974,4).value_or(0);
        }
        current=advance_deuteros_research_named_descriptor_status(descriptor,graphics,next,language,translator);
        if (!current.accepted) return reject(current.error);
        out.final_named=current;
        continue;
    } else if (comparison.path == DeuterosResearchAfterNonePath::status_marker) {
        if (comparison.stop_before_address != 0x25374 || *progress != 2)
            return reject("Named Research marker differs");
        const auto marker=advance_deuteros_research_after_none_marker(comparison,graphics,next);
        const auto first=advance_deuteros_research_marker_text(marker,nullptr,graphics,next,language,translator);
        const auto second=advance_deuteros_research_marker_text(marker,&first,graphics,next,language,translator);
        const auto number=advance_deuteros_research_marker_progress(second,graphics,next);
        const auto suffix=advance_deuteros_research_marker_suffix_text(number,graphics,next,language,translator);
        if (!marker.accepted || !first.accepted || !second.accepted || !number.accepted || !suffix.accepted)
            return reject("Named Research marker rendering failed");
        out.marker=marker; out.first=first; out.second=second; out.progress=number; out.suffix=suffix;
        out.stop_before_address=suffix.stop_before_address;
    } else {
        if (comparison.stop_before_address != 0x25372 || *progress == 2)
            return reject("Named Research return address differs");
        const auto cleared=next.apply({"named-research-return-"+std::to_string(named.selection_sequence),
            true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1f98c},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0}}});
        if (!cleared.accepted) return reject(cleared.error);
    }
    out.accepted=true;
    memory=std::move(next);
    return out;
    }
    return reject("Named Research redraw exceeded its bounded continuation");
}
} // namespace eon
