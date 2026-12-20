#pragma once

#include "engine/deuteros_amiga_news_wait_input_eon.hpp"
#include "engine/deuteros_amiga_callback_action_label_eon.hpp"
#include "engine/deuteros_amiga_news_post_planar_eon.hpp"

namespace eon {

// $1ff08 indexes $1e882 with D0's low byte. The decoder does not read
// $1be86. Mode 9 therefore shares the bounded renderer with mode 1 only
// when the actual News dispatcher supplied the same indexed source.
[[nodiscard]] inline DeuterosAmigaActionPackedTextEonResult
advance_deuteros_amiga_news_wait_packed(const DeuterosAmigaNewsWaitModeEonResult& mode,
    const DeuterosAmigaActionReturnEonResult& stream,
    const DeuterosAmigaNewsPostPlanarEonResult& clear,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!mode.accepted || !mode.cache_updated || mode.original_execution_observed
        || !mode.generation || mode.generation != graphics.generation || !mode.selection_sequence
        || mode.stop_before_address != 0x1fb9a || mode.value != 0x80000000U
        || mode.detail < 0xf0 || mode.detail > 0xf2 || !stream.accepted
        || !stream.checkpoint.eon_applied || stream.checkpoint.original_execution_observed
        || stream.checkpoint.generation != mode.generation || !stream.checkpoint.host_event_count
        || stream.checkpoint.stream_address != mode.stream_target
        || stream.checkpoint.stop_before_address != 0x1ff08 || stream.checkpoint.blank_count != 18
        || !clear.accepted || clear.original_execution_observed || clear.generation != mode.generation
        || clear.selection_sequence != mode.selection_sequence || clear.stop_before_address != 0x396ca
        || clear.cleared_address != 0x256c0 || clear.cleared_bytes != 0x7d00
        || 0x2ba98U < clear.cleared_address || 0x2ba98U + 4U > clear.cleared_address + clear.cleared_bytes
        || !matches(memory, 0x2ba98, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
        || read(memory, 0x1be88, 4) != mode.value || read(memory, 0x1be8c, 4) != mode.detail
        || read(memory, 0x222be, 1) != 0)
        return {false, "Deuteros News packed text lacks its owned mode and stream", {}};
    // $396bc cleared the old language source buffer. The selected bytes
    // remain in the destination workspace at $1e9da.
    return deuteros_action_packed_text_detail::advance(stream.checkpoint, graphics, memory, 9, true);
}

[[nodiscard]] inline DeuterosAmigaActionLabelEonResult
advance_deuteros_amiga_news_wait_label(const DeuterosAmigaNewsWaitModeEonResult& mode,
    const DeuterosAmigaActionPackedTextEonResult& packed,
    const DeuterosAmigaNewsPostPlanarEonResult& clear,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!mode.accepted || !mode.cache_updated || mode.original_execution_observed
        || mode.generation != graphics.generation || !mode.selection_sequence
        || !packed.accepted || packed.checkpoint.generation != mode.generation
        || !packed.checkpoint.eon_rendered || packed.checkpoint.original_execution_observed
        || packed.checkpoint.next_index != mode.detail || packed.checkpoint.stop_before_address != 0x1fb9a
        || !clear.accepted || clear.original_execution_observed || clear.generation != mode.generation
        || clear.selection_sequence != mode.selection_sequence || clear.stop_before_address != 0x396ca
        || clear.cleared_address != 0x256c0 || clear.cleared_bytes != 0x7d00
        || deuteros_action_button_detail::read(memory, 0x1be88, 4) != mode.value
        || deuteros_action_button_detail::read(memory, 0x1be8c, 4) != mode.detail
        || deuteros_action_button_detail::read(memory, 0x1be86, 1) != 9)
        return {false, "Deuteros News label lacks its owned packed text", {}};
    return deuteros_action_label_detail::advance(packed.checkpoint, graphics, memory, true);
}

// The label's local return reaches $2239e, which calls $1f3e0 before
// $223a4. A later real host release is still required while a button is held.
[[nodiscard]] inline DeuterosAmigaNewsWaitInputEonResult
advance_deuteros_amiga_news_wait_input_after_text(const DeuterosAmigaNewsWaitModeEonResult& mode,
    const DeuterosAmigaActionLabelEonResult& label,
    const std::optional<DeuterosAmigaNewsWaitInputEonResult>& waiting,
    const std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!mode.accepted || !mode.cache_updated || mode.original_execution_observed
        || mode.stop_before_address != 0x1fb9a || !label.accepted || !label.checkpoint.eon_rendered
        || label.checkpoint.original_execution_observed || label.checkpoint.generation != mode.generation
        || !label.checkpoint.host_event_count || label.checkpoint.stop_before_address != 0x1f3e0
        || (waiting ? host_event_count <= label.checkpoint.host_event_count
                    : host_event_count != label.checkpoint.host_event_count)
        || read(memory, 0x1be86, 1) != 9 || read(memory, 0x1be88, 4) != mode.value
        || read(memory, 0x1be8c, 4) != mode.detail
        || !matches(memory, 0x2239e, 6, "bd92e66d8ab61d098ff131eafe765873d3c423b57e6245e6700345620473c8ae"))
        return {false, "Deuteros News input lacks its completed text caller"};
    return deuteros_news_wait_input_detail::advance(mode, waiting, host_event_count, memory, true);
}

} // namespace eon
