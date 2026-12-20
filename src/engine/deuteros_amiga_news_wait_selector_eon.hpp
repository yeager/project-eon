#pragma once

#include "engine/deuteros_amiga_news_wait_dispatch_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"
#include "engine/deuteros_amiga_callback_selector_return_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitSelectorEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0, news_selection_sequence = 0;
    DeuterosAmigaTitleHitSelectionOutcome selection;
};

// $223f0 executes on the released input's current coordinates, even if the
// pointer has not moved. No new host event or pointer value is synthesized.
[[nodiscard]] inline DeuterosAmigaNewsWaitSelectorEonResult
advance_deuteros_amiga_news_wait_selector(const DeuterosAmigaNewsWaitDispatchEonResult& dispatch,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t stage_destination, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsWaitSelectorEonResult result;
    if (!dispatch.accepted || !dispatch.selector_ready || dispatch.action_pending
        || dispatch.original_execution_observed || !dispatch.generation || !dispatch.host_event_count
        || !dispatch.selection_sequence || dispatch.stop_before_address != 0x223f0
        || hit.generation() != dispatch.generation
        || read(memory, 0x1ffc8, 2) != dispatch.pointer_x || read(memory, 0x1ffce, 2) != dispatch.pointer_y
        || read(memory, 0x222be, 1) != 0
        || !matches(memory, 0x223f0, 0x370, "82dadd8a4a30271e9051f57913a6281a9861c0ff5baa44f0b136443932ed922b")) {
        result.error = "Deuteros News selector lacks its owned dispatch or pointer";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    const auto selected = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0,
        profile, stage, stage_destination, next);
    if (!selected.accepted || !selected.outcome) { result.error = selected.error; return result; }
    result.generation = dispatch.generation;
    result.host_event_count = dispatch.host_event_count;
    result.news_selection_sequence = dispatch.selection_sequence;
    result.selection = *selected.outcome;
    result.accepted = true;
    memory = std::move(next);
    hit = std::move(next_hit);
    return result;
}

[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_news_wait_highlight(const DeuterosAmigaNewsWaitSelectorEonResult& selected,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_hover_highlight_detail::advance(
        {selected.generation, 0x223f0, selected.accepted && selected.host_event_count != 0
            && selected.news_selection_sequence != 0}, selected.selection, graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaCallbackSelectorReturnEonResult
advance_deuteros_amiga_news_wait_selector_return(const DeuterosAmigaNewsWaitSelectorEonResult& selected,
    NativeRuntimeMemory& memory) {
    return deuteros_selector_return_detail::advance(
        {selected.generation, 0x223f0, selected.accepted && selected.host_event_count != 0
            && selected.news_selection_sequence != 0}, selected.selection, memory);
}

} // namespace eon
