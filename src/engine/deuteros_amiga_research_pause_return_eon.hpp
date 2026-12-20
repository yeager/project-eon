#pragma once

#include "engine/deuteros_amiga_research_hover_loop_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchPauseReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// $40574 calls $222c0, which can return into $4057a after the
// $22bb4 pause service. Admit only the immediate $22bca RTS branch.
[[nodiscard]] inline DeuterosAmigaResearchPauseReturnEon
advance_deuteros_amiga_research_pause_return(
    const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaCallbackSelectorReturnEonCheckpoint& returned,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchPauseReturnEon result;
    if (!selected.accepted || !selected.generation || !selected.host_event_count
        || !selected.selection.sequence || selected.selection.selector_changed
        || !returned.eon_applied || returned.original_execution_observed
        || returned.generation != selected.generation || returned.stop_before_address != 0x22bbc
        || read(memory, 0x22292, 4) != selected.selection.selector_identity
        || read(memory, 0x2229e, 2) != selected.selection.selector_index
        || read(memory, 0x137f6, 1) != 0 || !read(memory, 0x20291, 1)
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory, 0x22bb4, 0x22, "dd7120183da82bc5d4bf32f45f09b7adf948c8dfa521f7ed83c3066ea893a07f")) {
        result.error = "Deuteros Research pause return lacks its owned immediate branch";
        return result;
    }
    const auto applied = memory.apply({"deuteros-research-pause-return-" + std::to_string(selected.generation)
        + "-" + std::to_string(selected.selection.sequence), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = selected.generation;
    result.selection_sequence = selected.selection.sequence;
    result.host_event_count = selected.host_event_count;
    result.stop_before_address = 0x4057a;
    result.accepted = true;
    return result;
}

} // namespace eon
