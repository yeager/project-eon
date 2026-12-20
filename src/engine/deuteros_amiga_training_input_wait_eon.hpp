#pragma once

#include "engine/deuteros_amiga_training_packed_label_eon.hpp"
#include "engine/deuteros_amiga_callback_action_input_return_eon.hpp"

namespace eon {

namespace deuteros_training_input_wait_detail {
[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult advance(
    std::uint64_t generation, std::uint64_t initial_event,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionInputReturnEonResult result;
    const auto input = read(memory, 0x1ffd4, 2), bypass = read(memory, 0x1ee16, 1);
    const auto sprite = read(memory, 0x1ffd8, 1), gate = read(memory, 0x222be, 1);
    if (!generation || !initial_event || !event_count || !input || !bypass || !sprite || !gate
        || *sprite > 1 || *gate != 0
        || !matches(memory, 0x1f3e0, 0x18, "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0xe, "6de2c5ae891568f3f3dbb28e97e5a06370b0ab8751a1efa2417bcf78b37032d4")
        || !matches(memory, 0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
        result.error = "Deuteros Training input wait lacks its owned gate or source";
        return result;
    }
    if ((waiting && (!waiting->eon_applied || !waiting->waiting_for_release
            || waiting->generation != generation || event_count <= waiting->host_event_count))
        || (!waiting && event_count != initial_event)) {
        result.error = "Deuteros Training input wait requires its actual host event";
        return result;
    }
    auto& out = result.checkpoint;
    out.generation = generation; out.host_event_count = event_count;
    out.input_word = static_cast<std::uint16_t>(*input); out.eon_applied = true;
    if (!*bypass && (*input & 3U)) {
        out.waiting_for_release = true; out.stop_before_address = 0x1f3ea;
    } else if (!*sprite) {
        // $20238 must activate the sprite before $2022e or $223aa can run.
        out.stop_before_address = 0x20238;
    } else {
        const auto applied = memory.apply({"deuteros-training-input-return-" + std::to_string(generation)
            + "-" + std::to_string(event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
        out.selector_resumed = !(*input & 2U);
        out.stop_before_address = out.selector_resumed ? 0x223f0U : 0x223bcU;
    }
    result.accepted = true;
    return result;
}
} // namespace deuteros_training_input_wait_detail

// $1f3e0 waits for the actual host button release after the label.
// The initial host event belongs to the Training entry, while the label
// carries the selection sequence. Neither is synthesized here.
[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_training_input_wait(const DeuterosAmigaPackedLabelEonResult& label,
    const DeuterosAmigaTrainingEntryEonResult& entry,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!label.accepted || !label.eon_rendered || label.original_execution_observed
        || !entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !entry.host_event_count || !label.generation || label.generation != entry.generation
        || !label.selection_sequence || label.selection_sequence != entry.selection_sequence
        || label.stop_before_address != 0x1f3e0 || read(memory, 0x1be86, 1) != 1
        || read(memory, 0x1f974, 4) != label.cursor_after) {
        DeuterosAmigaActionInputReturnEonResult result;
        result.error = "Deuteros Training input wait lacks its owned label or entry";
        return result;
    }
    return deuteros_training_input_wait_detail::advance(label.generation, entry.host_event_count,
        waiting, host_event_count, memory);
}

// An unchanged display cache returns directly to the same $1f3e0 call.
[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_training_input_wait(const DeuterosAmigaTrainingModeReturnEonResult& mode,
    const DeuterosAmigaTrainingEntryEonResult& entry,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!mode.accepted || mode.cache_updated || mode.original_execution_observed
        || !entry.accepted || !entry.eon_applied || entry.original_execution_observed
        || !entry.host_event_count || !mode.generation || mode.generation != entry.generation
        || !mode.selection_sequence || mode.selection_sequence != entry.selection_sequence
        || mode.stop_before_address != 0x2239e || read(memory, 0x1be86, 1) != 1
        || read(memory, 0x1be88, 4) != mode.value || read(memory, 0x1be8c, 4) != mode.detail
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")) {
        DeuterosAmigaActionInputReturnEonResult result;
        result.error = "Deuteros Training input wait lacks its unchanged mode or entry";
        return result;
    }
    return deuteros_training_input_wait_detail::advance(mode.generation, entry.host_event_count,
        waiting, host_event_count, memory);
}

} // namespace eon
