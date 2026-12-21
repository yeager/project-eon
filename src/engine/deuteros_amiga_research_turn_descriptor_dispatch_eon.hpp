#pragma once
#include "engine/deuteros_amiga_research_turn_status_redraw_resume_eon.hpp"

namespace eon {
struct DeuterosResearchTurnDescriptorDispatchEon {
    bool accepted = false, original_execution_observed = false;
    std::uint32_t selected = 0, record = 0, stop_before_address = 0;
    std::string error;
};

// $2529c checks the selected record after the status redraw. The
// nonzero branch prepares A1 before the separate rectangle service.
[[nodiscard]] inline DeuterosResearchTurnDescriptorDispatchEon dispatch_deuteros_research_turn_descriptor(
    const DeuterosResearchTurnStatusRedrawEon& redraw, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnDescriptorDispatchEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!redraw.accepted || redraw.original_execution_observed || redraw.bar != 16
        || redraw.stop_before_address != 0x2529c || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x19d24, 4) != 0x19dfc
        || !matches(memory, 0x2529c, 0x2a, "12b010de7895b791686bf53159001b37d7cc05264127b12cebc8acf8c8e98f62"))
        return reject("Research descriptor dispatch lacks owned redraw or source");
    const auto selection = read(memory, 0x19dff, 1);
    if (!selection || *selection > 16U) return reject("Research descriptor selection is unowned or unsupported");
    out.selected = *selection;
    if (*selection) {
        out.record = 0x19e54U + (*selection - 1U) * 0x28U;
        out.stop_before_address = 0x252b8;
    } else out.stop_before_address = 0x252c6;
    out.accepted = true;
    return out;
}
} // namespace eon
