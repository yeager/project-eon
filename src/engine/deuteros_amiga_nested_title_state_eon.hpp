#pragma once

#include "engine/deuteros_amiga_nested_title_update_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedTitleStateEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t callback = 0x20d62, stop_before_address = 0x20d62;
    std::uint16_t local_word = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedTitleStateEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleStateEonCheckpoint checkpoint;
};

// The clear $202bc branch of $20cba returns without invoking a graphics
// service. Retain the caller's word across that local branch.
[[nodiscard]] inline DeuterosAmigaNestedTitleStateEonResult
advance_deuteros_amiga_nested_title_state(
    const DeuterosAmigaNestedTitleUpdateEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaNestedTitleStateEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto is_zero_word = [&memory](std::uint32_t address) {
        const auto bytes = memory.read_linear_range(address, 2);
        return bytes && (*bytes)[0] == 0 && (*bytes)[1] == 0;
    };
    if (!previous.eon_completed || !previous.generation || previous.stop_before_address != 0x20d4e
        || !matches(0x20d4e, 20, "e3b098a82d55c381c11fd96a7e229f5bc5f3d9953c5836a32f4f864face3d874")
        || !matches(0x20cba, 0x34, "ca35799468d0c3d9063c6a62af1fff7ef7ed162bbdce71ef0d2c8c2167e0125a")
        || !is_zero_word(0x202bc) || !memory.read_linear_range(0x22d34, 2)
        || !memory.read_linear_range(0x222b2, 4)) {
        result.error = "Deuteros nested title state lacks its owned caller or clear local branch";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-nested-title-state-" + std::to_string(previous.generation)
        + "-visit-" + std::to_string(memory.revision()),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 7},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222b2},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.local_word = 7;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
