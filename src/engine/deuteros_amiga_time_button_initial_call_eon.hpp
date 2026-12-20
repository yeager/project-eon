#pragma once

#include "engine/deuteros_amiga_research_turn_delivery_eon.hpp"

namespace eon {

struct DeuterosAmigaTimeButtonInitialCallEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// $23f60 calls $20cba, then $20536 and $23ca8 at $23f7e.
// The first call precedes the held-button loop at $23f96. A pending
// $20291 flag can have been set by an earlier VBL. No same-pulse rollover
// or second mouse edge is required by this caller.
[[nodiscard]] inline DeuterosAmigaTimeButtonInitialCallEon
begin_deuteros_amiga_time_button_initial_call(
    const DeuterosAmigaCallbackActionPlanarEonCheckpoint& planar, NativeRuntimeMemory& memory) {
    DeuterosAmigaTimeButtonInitialCallEon result;
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto input = read(0x1ffd4, 2), window = read(0x2027c, 2);
    if (!planar.eon_applied || planar.original_execution_observed || !planar.generation
        || !planar.host_event_count || planar.stop_before_address != 0x23f78
        || planar.next_word != 1 || read(0x202bc, 2) != 1
        || read(0x23f5e, 2) != planar.prior_word || !input || !(*input & 1U)
        || !window || read(0x20291, 1) != 1
        || !matches(0x23f60, 24, "13bbecb5651d1a609b66c125e889c4081d6a30532af2d59b089b1c6c9182c0e8")
        || !matches(0x23f78, 0x28, "c4f4dc081104bc063885f6ea0f0fbf56797c460019d4e75aab011d89a4ee077b")
        || !matches(0x20536, 0x26, "39079c131eaa63293207214b2d0f43bf9f19ca8f3faf87c80a36ba310549c7e7")
        || !matches(0x23ca8, 0x12, "85bef4d2ac9fa1f2538b49a527806e47b1856c976c99f4d1428f461d2a0fc6a9")) {
        result.error = "Deuteros initial time call lacks its owned planar, input, pending turn or code";
        return result;
    }
    // $20536 saves and replaces the clock window. Stop before $23ca8;
    // simulation services and their resource checks remain separate.
    NativeRuntimeEffectBatch effects{"deuteros-time-initial-call-" + std::to_string(planar.generation)
        + "-" + std::to_string(planar.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x20276, MemoryTransferElementWidth::word, *window);
    add(0x2027c, MemoryTransferElementWidth::word, 0x38);
    add(0x2027e, MemoryTransferElementWidth::word, 0x3c);
    add(0x20280, MemoryTransferElementWidth::longword, 0x64);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.accepted = result.eon_applied = true;
    result.generation = planar.generation;
    result.host_event_count = planar.host_event_count;
    result.stop_before_address = 0x23ca8;
    return result;
}

// $23ca8 is entered directly from the first button call, before any
// release check. The event identifies this invocation, not a VBL pulse.
[[nodiscard]] inline DeuterosAmigaResearchTurnDeliveryEon
advance_deuteros_amiga_initial_time_turn_delivery(
    const DeuterosAmigaTimeButtonInitialCallEon& call, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!call.accepted || !call.eon_applied || call.original_execution_observed
        || !call.generation || !call.host_event_count || call.stop_before_address != 0x23ca8
        || read(memory, 0x20291, 1) != 1 || read(memory, 0x202bc, 2) != 1
        || !matches(memory, 0x23ca8, 0x52, "69a2926023b8705de8a93f13e4b9e936aeeaa145afdf3dfae17316b6257b880c")) {
        DeuterosAmigaResearchTurnDeliveryEon result;
        result.error = "Deuteros initial time delivery lacks its owned call or pending turn";
        return result;
    }
    return deuteros_research_turn_delivery_detail::deliver(call.generation, call.host_event_count, memory);
}

// Retain the enclosing button loop as a host continuation after the
// admitted initial call. The simulation's own boundary is tracked separately.
[[nodiscard]] inline DeuterosAmigaActionButtonEonResult
retain_deuteros_amiga_time_button_wait(
    const DeuterosAmigaTimeButtonInitialCallEon& call,
    const DeuterosAmigaCallbackActionPlanarEonCheckpoint& planar, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionButtonEonResult result;
    const auto input = read(memory, 0x1ffd4, 2);
    if (!call.accepted || !call.eon_applied || call.original_execution_observed
        || !planar.eon_applied || planar.original_execution_observed
        || call.generation != planar.generation || call.host_event_count != planar.host_event_count
        || call.stop_before_address != 0x23ca8 || planar.stop_before_address != 0x23f78
        || !input || !(*input & 1U) || read(memory, 0x202bc, 2) != 1
        || read(memory, 0x23f5e, 2) != planar.prior_word
        || !matches(memory, 0x23f78, 0x28, "c4f4dc081104bc063885f6ea0f0fbf56797c460019d4e75aab011d89a4ee077b")) {
        result.error = "Deuteros initial time continuation lacks its owned caller or input";
        return result;
    }
    result.checkpoint = {call.generation, call.host_event_count, planar.prior_word,
        static_cast<std::uint16_t>(*input), 0x23f96,
        DeuterosAmigaActionButtonPhase::waiting_release, true, false, std::nullopt};
    result.checkpoint.initial_time_called = true;
    result.accepted = true;
    return result;
}

} // namespace eon
