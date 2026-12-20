#pragma once

#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaProductionEntryPrefixEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// Lower-map Production selects $25128. Its first instruction clears
// $250ca, then calls the separate view service at $24c60.
[[nodiscard]] inline DeuterosAmigaProductionEntryPrefixEon
advance_deuteros_amiga_production_entry_prefix(
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionEntryPrefixEon result;
    if (!selection.sequence || !selection.map_slot_valid || selection.map_slot != 0
        || selection.branch != DeuterosAmigaTitleHitMapBranch::lower
        || selection.selector_identity != 13 || selection.selector_index != 9
        || selection.dispatch_target != 0x25128U || selection.caller_indirect_call_address != 0x2238e
        || !button.eon_applied || button.original_execution_observed || !button.generation
        || !button.host_event_count || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || dispatch.sequence != selection.sequence || dispatch.selector_identity != 13
        || dispatch.selector_index != 9 || dispatch.action_target != 0x25128 || dispatch.mode_word != 1
        || dispatch.stop_before_address != 0x2238e || dispatch.original_action_call_executed
        || read(memory, 0x22292, 4) != 13 || read(memory, 0x2229e, 2) != 9
        || read(memory, 0x212d4, 4) != 0x25128 || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !read(memory, 0x250ca, 2)
        || !matches(memory, 0x214fe, 28, "4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562")
        || !matches(memory, 0x212d4, 4, "5ef6b07f1dfb776b79d1dbb774cf2eaa63a6e38ac9f8aab4c5e8e18fc40d6a60")
        || !matches(memory, 0x2237c, 0x14, "b7d28be851de12036cb80c48ec272210abfd52955e0ea337a81ffe45908270f6")
        || !matches(memory, 0x25128, 0x40, "8c4645db7b58ba93f69062563dfdcc0169c000e8ca7bdc5499eb0a2f1be0d2ac")
        || !matches(memory, 0x24c60, 0x50, "e65fe84cf0cf636b5f2b8f0b11f0ef46a6a9fdcc91a0a90a9a04b028544fd29d")) {
        result.error = "Deuteros Production entry lacks its owned selection, caller or source";
        return result;
    }
    const auto applied = memory.apply({"deuteros-production-entry-" + std::to_string(button.generation)
        + "-" + std::to_string(button.host_event_count), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x250ca},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = button.generation;
    result.selection_sequence = selection.sequence;
    result.host_event_count = button.host_event_count;
    result.stop_before_address = 0x25130;
    result.accepted = result.eon_applied = true;
    return result;
}

} // namespace eon
