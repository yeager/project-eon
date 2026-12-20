#pragma once

#include "engine/deuteros_amiga_research_action_return_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_return_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_research_selector_source_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchSelectorEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0, previous_selection_sequence = 0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

// The release returns to $223f0 with the existing pointer coordinates.
// Run the same owned hit map even when the pointer has not moved.
[[nodiscard]] inline DeuterosAmigaResearchSelectorEon
advance_deuteros_amiga_research_selector(const DeuterosAmigaResearchInputWaitEon& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchSelectorEon result;
    const auto x = read(memory, 0x1ffc8, 2), y = read(memory, 0x1ffce, 2);
    if (!input.accepted || input.waiting_for_release || !input.generation || !input.host_event_count
        || !input.selection_sequence || input.stop_before_address != 0x223f0
        || (input.input_word & 3U) || read(memory, 0x1ffd4, 2) != input.input_word
        || read(memory, 0x222be, 1) != 0 || !x || !y || *x >= 320 || *y >= 200
        || hit.generation() != input.generation || hit.last_sequence() != input.selection_sequence
        || !matches_deuteros_research_selector_source(memory)) {
        result.error = "Deuteros Research selector lacks its owned release, pointer or source";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    const auto selected = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0,
        profile, stage, destination, next);
    if (!selected.accepted || !selected.outcome) { result.error = selected.error; return result; }
    result.generation = input.generation; result.host_event_count = input.host_event_count;
    result.previous_selection_sequence = input.selection_sequence;
    result.selection = *selected.outcome; result.accepted = true;
    memory = std::move(next); hit = std::move(next_hit);
    return result;
}

[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_research_selector_highlight(const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_hover_highlight_detail::advance(
        {selected.generation, 0x223f0, selected.accepted && selected.host_event_count
            && selected.selection.sequence > selected.previous_selection_sequence},
        selected.selection, graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaCallbackSelectorReturnEonResult
advance_deuteros_amiga_research_selector_return(const DeuterosAmigaResearchSelectorEon& selected,
    NativeRuntimeMemory& memory) {
    return deuteros_selector_return_detail::advance(
        {selected.generation, 0x223f0, selected.accepted && selected.host_event_count
            && selected.selection.sequence > selected.previous_selection_sequence},
        selected.selection, memory);
}

struct DeuterosAmigaResearchAlternateDispatchEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t target = 0, return_address = 0, stop_before_address = 0;
};

// The alternate branch calls the live pointer, or the source's fallback.
// Stop before the indirect JSR; the target requires its own adapter.
[[nodiscard]] inline DeuterosAmigaResearchAlternateDispatchEon
advance_deuteros_amiga_research_alternate_dispatch(const DeuterosAmigaResearchInputWaitEon& input,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchAlternateDispatchEon result;
    const auto pointer = read(memory, 0x222a2, 4);
    if (!input.accepted || input.waiting_for_release || !input.generation || !input.host_event_count
        || !input.selection_sequence || input.stop_before_address != 0x223bc || !(input.input_word & 2U)
        || read(memory, 0x1ffd4, 2) != input.input_word || read(memory, 0x222be, 1) != 0
        || !pointer || (*pointer && ((*pointer & 1U) || *pointer < 0x13000U || *pointer >= 0x7fa00U))
        || !matches(memory, 0x223bc, 0x24, "7d3189081e6e09cfa0e61fb44a615dd7bab2a46425bcf26431d6e1fc827686d9")) {
        result.error = "Deuteros Research alternate dispatch lacks its owned input, pointer or code";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-research-alternate-" + std::to_string(input.generation)
        + "-" + std::to_string(input.host_event_count), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}};
    if (!*pointer) effects.effects.push_back({2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = input.generation; result.host_event_count = input.host_event_count;
    result.target = *pointer ? *pointer : 0x36a8cU; result.return_address = 0x223de;
    result.stop_before_address = 0x223dc; result.accepted = true;
    return result;
}

} // namespace eon
