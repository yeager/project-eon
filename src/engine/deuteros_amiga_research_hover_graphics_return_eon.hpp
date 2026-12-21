#pragma once

#include "engine/deuteros_amiga_research_hover_loop_eon.hpp"

namespace eon {

struct DeuterosResearchHoverGraphicsReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    DeuterosAmigaCallbackSelectorReturnEonCheckpoint returned;
    DeuterosAmigaResearchHoverLoopEon loop;
};

// $23e60 clears the pending graphics flag and scans the 160-entry
// display queue. This path admits an empty queue and the ordinary return.
// The caller then continues at $40580 with its original selector receipt.
[[nodiscard]] inline DeuterosResearchHoverGraphicsReturnEon
resume_deuteros_research_hover_graphics(
    const DeuterosAmigaResearchHoverLoopEon& loop,
    const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaCallbackSelectorReturnEonCheckpoint& returned,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchHoverGraphicsReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!loop.accepted || loop.queue_empty || loop.stop_before_address != 0x23e60
        || !selected.accepted || selected.selection.selector_changed || !selected.generation
        || loop.generation != selected.generation || loop.selection_sequence != selected.selection.sequence
        || loop.host_event_count != selected.host_event_count
        || !returned.eon_applied || returned.original_execution_observed
        || returned.generation != selected.generation || returned.stop_before_address != 0x23e60
        || read(memory, 0x22292, 4) != selected.selection.selector_identity
        || read(memory, 0x20291, 1) != 0 || read(memory, 0x20290, 1) != 1
        || read(memory, 0x137f6, 1) != 1 || read(memory, 0x22d34, 2) != 5
        || !matches(memory, 0x23e60, 0x98, "018dea29282ffe9d19142154d59a26f01e867b1217409e82d5a7651178cf602d")
        || !matches(memory, 0x4057a, 6, "48d0a637aaa17ddf862d546ff8a31c28686b96322b55e7287edba6525bb5bcf0"))
        return reject("Deuteros Research hover graphics lacks its owned ordinary return");
    for (unsigned index = 0; index < 160; ++index)
        if (read(memory, 0x1be90U + index, 1) != 0)
            return reject("Deuteros Research hover graphics requires the empty display queue");

    auto next = memory;
    using Width = MemoryTransferElementWidth;
    const auto cleared = next.apply({"deuteros-research-hover-graphics-"
        + std::to_string(selected.generation) + "-" + std::to_string(selected.selection.sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20290}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x23e5e}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!cleared.accepted) return reject(cleared.error);
    const auto resumed = advance_deuteros_amiga_research_selector_return(selected, next);
    if (!resumed.accepted) return reject(resumed.error);
    if (resumed.checkpoint.stop_before_address == 0x23e60)
        return reject("Deuteros Research hover graphics flag remained set");
    result.returned = resumed.checkpoint;
    result.loop = advance_deuteros_amiga_research_hover_loop_after_return(selected, result.returned, next);
    if (!result.loop.accepted) return reject(result.loop.error);
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
