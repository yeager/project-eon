#pragma once

#include "engine/deuteros_amiga_callback_action_label_eon.hpp"

namespace eon {

struct DeuterosAmigaActionInputReturnEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t input_word = 0;
    bool waiting_for_release = false, selector_resumed = false;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaActionInputReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionInputReturnEonCheckpoint checkpoint;
};

namespace deuteros_action_input_return_detail {
struct Boundary {
    std::uint64_t generation, host_event_count;
    std::uint32_t stop_before_address;
    bool admitted;
};

// $1f3e0 waits while either button bit is set when $1ee16 is clear.
// On release $2022a clears the transition, then $223b8 tests bit 1.
[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance(
    const Boundary previous,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionInputReturnEonResult result;
    const auto input = read(memory, 0x1ffd4, 2);
    if (!previous.admitted || !previous.generation || !previous.host_event_count
        || previous.stop_before_address != 0x1f3e0 || !input || !host_event_count
        || read(memory, 0x1ee16, 1) != 0 || read(memory, 0x1ffd8, 1) != 1
        || read(memory, 0x222be, 1) != 0
        || !matches(memory, 0x1f3e0, 0x18, "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0xe, "6de2c5ae891568f3f3dbb28e97e5a06370b0ab8751a1efa2417bcf78b37032d4")
        || !matches(memory, 0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
        result.error = "Deuteros action input return lacks its owned caller or zero-mode gate";
        return result;
    }
    if (waiting && (!waiting->eon_applied || !waiting->waiting_for_release
            || waiting->generation != previous.generation
            || host_event_count <= waiting->host_event_count)) {
        result.error = "Deuteros action input return requires a later host event";
        return result;
    }
    if (!waiting && host_event_count != previous.host_event_count) {
        result.error = "Deuteros action input return lacks the initial host event";
        return result;
    }
    auto& out = result.checkpoint;
    out.generation = previous.generation;
    out.host_event_count = host_event_count;
    out.input_word = static_cast<std::uint16_t>(*input);
    out.eon_applied = true;
    if (*input & 3U) {
        out.waiting_for_release = true;
        out.stop_before_address = 0x1f3ea;
        result.accepted = true;
        return result;
    }
    const auto applied = memory.apply({"deuteros-action-input-return-"
        + std::to_string(previous.generation) + "-" + std::to_string(host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    // LSR.B #2 at $223b8 puts original bit 1 in carry.
    out.selector_resumed = !(*input & 2U);
    out.stop_before_address = out.selector_resumed ? 0x223f0U : 0x223bcU;
    result.accepted = true;
    return result;
}
} // namespace deuteros_action_input_return_detail

[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_action_input_return(
    const DeuterosAmigaActionReturnEonCheckpoint& previous,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    return deuteros_action_input_return_detail::advance(
        {previous.generation, previous.host_event_count, previous.stop_before_address,
            previous.eon_applied && !previous.original_execution_observed},
        waiting, host_event_count, memory);
}

[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_action_input_return(
    const DeuterosAmigaActionLabelEonCheckpoint& previous,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    return deuteros_action_input_return_detail::advance(
        {previous.generation, previous.host_event_count, previous.stop_before_address,
            previous.eon_rendered && !previous.original_execution_observed},
        waiting, host_event_count, memory);
}
} // namespace eon
