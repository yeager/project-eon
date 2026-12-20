#pragma once

#include "engine/deuteros_amiga_research_dispatch_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchEntryEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t row_address = 0, stop_before_address = 0, return_address = 0;
    std::uint16_t flags_after = 0;
    bool original_execution_observed = false;
};

// Model only the local descriptor call in Research. The following BSR
// enters a separate routine with device and drawing services.
[[nodiscard]] inline DeuterosAmigaResearchEntryEon
advance_deuteros_amiga_research_entry_eon(const DeuterosAmigaResearchClickEon& click,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchEntryEon result;
    if (!click.accepted || !click.button.eon_applied || click.button.original_execution_observed
        || !click.button.generation || !click.button.host_event_count
        || click.button.stop_before_address != 0x22354 || !(click.button.input_word & 1U)
        || !click.target.accepted || click.target.target != 0x255c0
        || click.target.call != 0x2238e || click.target.return_address != 0x22390
        || click.target.original_execution_observed || click.dispatch.original_action_call_executed
        || click.dispatch.selector_index != 16 || click.dispatch.selector_identity != 12
        || click.dispatch.sequence != click.target.selection_sequence
        || click.dispatch.action_target != 0x255c0 || click.dispatch.mode_word != 1
        || read(memory, 0x22292, 4) != 12 || read(memory, 0x2229e, 2) != 16
        || read(memory, 0x212f0, 4) != 0x255c0 || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x3f7be, 2) != click.dispatch.flags_after
        || !matches(memory, 0x255c0, 0x32, "4d4dff411cbc1b003593a6b836026d88832c99a7c136ef0722bb2ccb1e866008")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f99e, 14, "bb677b1d9ed4d91101c94b24909679e0ead51d3d625556aadd6dc1b83fceb547")) {
        result.error = "Deuteros Research entry lacks its owned caller or descriptor";
        return result;
    }
    const auto row = memory.read_linear_range(0x3f99e, 14);
    if (!row || ((*row)[0] & 0x80U)) {
        result.error = "Deuteros Research descriptor pointer is unsupported";
        return result;
    }
    const auto flags = static_cast<std::uint16_t>(click.dispatch.flags_after | 3U);
    NativeRuntimeEffectBatch effects{"deuteros-research-entry-"
        + std::to_string(click.button.generation) + "-" + std::to_string(click.button.host_event_count), true, {}};
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, flags});
    for (const auto destination : {0x3f7deU, 0x3f7ecU})
        for (std::size_t i = 0; i < row->size(); ++i)
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, destination + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*row)[i]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = click.button.generation;
    result.selection_sequence = click.dispatch.sequence;
    result.host_event_count = click.button.host_event_count;
    result.row_address = 0x3f99e;
    result.stop_before_address = 0x255ca;
    result.return_address = 0x22390;
    result.flags_after = flags;
    result.accepted = true;
    return result;
}

} // namespace eon
