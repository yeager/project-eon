#pragma once

#include "engine/deuteros_amiga_compressed_title_text_eon.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"

namespace eon {

// Earth City re-enters the initializer with the same $a0 text selector.
// Admit the live dispatch and its owned cursor before using the bounded
// text renderer. The selected stream determines the source of THE SUN.
[[nodiscard]] inline DeuterosAmigaCompressedTitleTextEonResult
advance_deuteros_amiga_earth_city_text(
    const DeuterosAmigaTitleInitializerEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaCompressedTitleTextEonResult result;
    result.error = "Deuteros Earth City text lacks its owned initializer dispatch";
    const bool english = previous.command_stream_address == 0x1d6b7;
    const bool french = previous.command_stream_address == 0x1d7bb;
    const auto source = english ? 0x1ecb9U : french ? 0x1ecb5U : 0x1ecb6U;
    if (!previous.generation || previous.generation != graphics.generation
        || !previous.eon_branch_only || previous.merged_into_observed_guest_state
        || !previous.title_action_candidate || previous.selected_selector_index != 7
        || previous.selected_selector_identity != 4 || previous.selected_action_target != 0x20cfe
        || (!english && !french && previous.command_stream_address != 0x1d807)
        || !previous.eon_initializer_dispatch_completed || previous.next_initializer_index != 0xa0
        || previous.initializer_dispatch_target != source || previous.pending_glyph_source != source
        || previous.pending_glyph_code != 0x54 || previous.stop_before_address != 0x1ff50
        || previous.unresolved_call_target != 0x1fbe6
        || previous.pending_glyph_destination != previous.second_position
        || memory.read_linear_range(0x1e9c2, 2) !=
            std::optional{std::vector<std::uint8_t>{4,
                static_cast<std::uint8_t>(english ? 0x37 : french ? 0x33 : 0x34)}})
        return result;
    // The existing renderer validates the caller, selected word, source,
    // masks, font, display bounds and cursor against owned memory.
    DeuterosAmigaPostInitializerCommandEonCheckpoint caller;
    caller.generation = previous.generation;
    caller.stream = previous.command_stream_address;
    caller.position = previous.pending_glyph_destination;
    caller.next_d0 = previous.next_initializer_index;
    caller.eon_rendered = true;
    return advance_deuteros_amiga_compressed_title_text(caller, graphics, memory,
        DeuterosAmigaInvocation::earth_city);
}

} // namespace eon
