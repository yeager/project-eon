#pragma once

#include "engine/deuteros_amiga_callback_hover_text_eon.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"

#include <algorithm>
#include <array>
#include <exception>
#include <utility>

namespace eon {

struct DeuterosAmigaEarthCityEntryEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitleInitializerEonCheckpoint checkpoint;
};

// The Earth City hit selects the same local $20cfe entry used by the title
// initializer. Commit its verified prefix to the active Eon state only.
[[nodiscard]] inline DeuterosAmigaEarthCityEntryEonResult
advance_deuteros_amiga_earth_city_entry(const DeuterosAmigaHoverTextEonCheckpoint& hover,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    std::span<const std::uint8_t> original_stage, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaEarthCityEntryEonResult result;
    const bool french = read(memory, 0x1c5da, 2) == 0x0d0c;
    if (!hover.eon_rendered || hover.original_execution_observed || !hover.generation
        || hover.selection_sequence != selection.sequence || hover.source_offset != (french ? 0x13764U : 0x15fe0U)
        || hover.source_size != (french ? 11U : 9U) || hover.text_key != (french
            ? "deuteros.amiga.title.earth-city-french" : "deuteros.amiga.title.earth-city")
        || hover.stop_before_address != 0x1fbae || !button.eon_applied
        || button.original_execution_observed || button.generation != hover.generation
        || !button.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x
        || button.pointer_y != selection.mouse_y || selection.selector_index != 7
        || selection.selector_identity != 4 || selection.dispatch_target != 0x20cfe
        || selection.branch != DeuterosAmigaTitleHitMapBranch::upper
        || dispatch.sequence != selection.sequence || dispatch.action_target != 0x20cfe
        || read(memory, 0x1ffd4, 2) != button.input_word || read(memory, 0x22292, 4) != 4
        || read(memory, 0x2229e, 2) != 7 || read(memory, 0x3f7be, 2) != dispatch.flags_after
        || !matches(memory, french ? 0x1c7e6U : 0x1c7e2U, french ? 12U : 10U, french
            ? "9214f21bd6123c49ae9391a263f0961ec5bee1a9a4760243918f92bc2ef6475a"
            : "105f770919190e9f86db5ba67fd30d16b50ca172ad0afda77baaa303aa9ba9f1")) {
        result.error = "Deuteros Earth City entry lacks its owned hover, button or dispatch";
        return result;
    }
    if (original_stage.size() != 0x6ca00) {
        result.error = "Deuteros Earth City entry lacks its title stage";
        return result;
    }
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::size_t>, 2>{{
            {0x22354, 60}, {0x212b0, 64}}}) {
        const auto live = memory.read_linear_range(address, size);
        const auto offset = static_cast<std::size_t>(address - 0x13000U);
        if (!live || !std::equal(live->begin(), live->end(), original_stage.begin() + static_cast<std::ptrdiff_t>(offset))) {
            result.error = "Deuteros Earth City caller or action table differs from its source";
            return result;
        }
    }
    try {
        DeuterosAmigaTitleInitializerEonCompatibilityService initializer(
            hover.generation, selection, dispatch, profile, original_stage, memory);
        auto next = memory;
        const NativeRuntimeEffectScope scope("deuteros-earth-city-entry-"
            + std::to_string(hover.generation) + "-" + std::to_string(button.host_event_count));
        const auto applied = next.apply(initializer.effects());
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.checkpoint = initializer.checkpoint();
        memory = std::move(next);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string(error.what()) + " flags_before="
            + std::to_string(dispatch.flags_before) + " flags_after="
            + std::to_string(dispatch.flags_after) + " selector_entry="
            + std::to_string(selection.selector_entry_address) + " caller="
            + std::to_string(selection.caller_indirect_call_address);
    }
    return result;
}

} // namespace eon
