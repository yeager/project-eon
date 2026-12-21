#pragma once

#include "engine/deuteros_amiga_research_turn_descriptor_dispatch_eon.hpp"

namespace eon {
struct DeuterosResearchTurnRedrawCompleteEon {
    bool accepted = false;
    std::string error;
    std::uint64_t execution_id = 0;
    std::uint32_t rendered_bars = 0;
    DeuterosResearchTurnDescriptorDispatchEon dispatch;
};

// Complete the bounded $25178 scan before the $2529c descriptor test.
// The execution identifier belongs to this local pass and carries no input
// or callback provenance. The two descriptor services remain separate.
[[nodiscard]] inline DeuterosResearchTurnRedrawCompleteEon
complete_deuteros_research_turn_status_redraw(
    DeuterosResearchTurnStatusRedrawEon scan, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory, std::uint64_t execution_id) {
    DeuterosResearchTurnRedrawCompleteEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!execution_id || !scan.accepted || scan.original_execution_observed)
        return reject("Research redraw completion lacks its local execution or scan");
    auto next = memory;
    unsigned previous_bar = 0;
    bool have_previous = false;
    for (unsigned index = 0; scan.accepted && scan.bar < 16 && index < 16; ++index) {
        if (have_previous && scan.bar <= previous_bar) return reject("Research redraw did not advance");
        previous_bar = scan.bar; have_previous = true;
        const auto glyph = advance_deuteros_research_turn_status_bar_glyph(scan, graphics, next, execution_id);
        if (!glyph.accepted) return reject(glyph.error);
        ++out.rendered_bars;
        scan = resume_deuteros_research_turn_status_redraw(glyph, graphics, next, execution_id);
    }
    if (!scan.accepted) return reject(scan.error);
    out.dispatch = dispatch_deuteros_research_turn_descriptor(scan, next);
    if (!out.dispatch.accepted) return reject(out.dispatch.error);
    out.execution_id = execution_id;
    out.accepted = true;
    memory = std::move(next);
    return out;
}
} // namespace eon
