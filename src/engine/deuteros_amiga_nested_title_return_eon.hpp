#pragma once

#include "engine/deuteros_amiga_nested_title_descriptor_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedTitleReturnEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t callback = 0x20d62, stop_before_address = 0x20d2c, call_target = 0x3f7a8;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedTitleReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleReturnEonCheckpoint checkpoint;
};

// Follow the local caller after the verified descriptor returns. The next
// service is left pending until its own state and effects are admitted.
[[nodiscard]] inline DeuterosAmigaNestedTitleReturnEonResult
advance_deuteros_amiga_nested_title_return(
    const DeuterosAmigaNestedTitleDescriptorEonCheckpoint& previous, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaNestedTitleReturnEonResult result;
    if (!previous.eon_decoded || !previous.generation || previous.return_address != 0x20d18
        || !previous.stream.eon_decoded || previous.stream.generation != previous.generation
        || previous.stream.stop_before_address != 0x41e40) {
        result.error = "Deuteros nested title return lacks its owned descriptor";
        return result;
    }
    const auto caller = memory.read_linear_range(0x20d18, 20);
    const auto pointer = memory.read_linear_range(0x222aa, 4);
    const auto flag = memory.read_linear_range(0x1be86, 1);
    if (!caller || to_hex(sha256(*caller)) !=
            "fa3bcfa5da21850473595c4fa02f67c9672f19f641ea9f83f38ee00454c3b9ae"
        || !pointer || (*pointer != std::vector<std::uint8_t>{0, 0, 0, 0}
            && !(scope == "-earth-city" && *pointer == std::vector<std::uint8_t>{0, 2, 0x0d, 0x62}))
        || !flag) {
        result.error = "Deuteros nested title return lacks its owned caller or state";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-nested-title-return-" + std::to_string(previous.generation)
        + std::string(scope) + "-visit-" + std::to_string(memory.revision()),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222aa},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x20d62},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be86},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
