#pragma once

#include "engine/deuteros_amiga_department_hover_text_eon.hpp"
#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingEntryEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, return_address = 0;
    std::uint16_t palette_index = 0, flags_after = 0;
    bool eon_applied = false, original_execution_observed = false;
};

// Training's $242d0 entry copies the two descriptor slots through
// $3fbf8, then calls $2421a. Stop before its palette service.
[[nodiscard]] inline DeuterosAmigaTrainingEntryEonResult
advance_deuteros_amiga_training_entry(const DeuterosAmigaHoverTextEonCheckpoint& hover,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingEntryEonResult result;
    const bool key = hover.text_key == "deuteros.amiga.title.training-english"
        || hover.text_key == "deuteros.amiga.title.training-french"
        || hover.text_key == "deuteros.amiga.title.training-german";
    if (!key || !hover.eon_rendered || hover.original_execution_observed
        || !hover.generation || hover.selection_sequence != selection.sequence
        || hover.stop_before_address != 0x1fbae || !button.eon_applied
        || button.original_execution_observed || button.generation != hover.generation
        || !button.host_event_count || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || selection.branch != DeuterosAmigaTitleHitMapBranch::lower
        || selection.selector_identity != 10 || selection.selector_index != 15 || selection.dispatch_target != 0x242d0
        || dispatch.sequence != selection.sequence || dispatch.selector_identity != 10
        || dispatch.selector_index != 15 || dispatch.action_target != 0x242d0 || dispatch.mode_word != 1
        || dispatch.stop_before_address != 0x2238e || dispatch.original_action_call_executed
        || read(memory, 0x22292, 4) != 10 || read(memory, 0x2229e, 2) != 15
        || read(memory, 0x212ec, 4) != 0x242d0 || read(memory, 0x3f752, 1) != 0
        || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x242d0, 0x2a, "db2b36e31b0d7a5f047a29ef3361a586de5c5efc2cedb9fd968d3279043daa2e")
        || !matches(memory, 0x2421a, 0x30, "fbd42696109ccb53ce316eb1525d2ea771042623c9d7cdac00cce84ae4486b07")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f9ac, 14, "6a01d2abb585f3bd99d565143c3ddf2d2c4939f955ae290944fa9b804f075112")) {
        result.error = "Deuteros Training entry lacks its owned selection, caller or descriptor";
        return result;
    }
    const auto row = memory.read_linear_range(0x3f9ac, 14);
    if (!row || ((*row)[0] & 0x80U)) {
        result.error = "Deuteros Training descriptor is unsupported";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-entry-" + std::to_string(hover.generation)
        + "-" + std::to_string(button.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, MemoryTransferElementWidth::word, dispatch.flags_after | 3U);
    for (std::uint32_t i = 0; i < 14; ++i) {
        add(0x3f7deU + i, MemoryTransferElementWidth::byte, (*row)[i]);
        add(0x3f7ecU + i, MemoryTransferElementWidth::byte, (*row)[i]);
    }
    add(0x241e8, MemoryTransferElementWidth::byte, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = hover.generation;
    result.selection_sequence = selection.sequence;
    result.host_event_count = button.host_event_count;
    result.stop_before_address = 0x24226;
    result.return_address = 0x242de;
    result.palette_index = 0;
    result.flags_after = static_cast<std::uint16_t>(dispatch.flags_after | 3U);
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
