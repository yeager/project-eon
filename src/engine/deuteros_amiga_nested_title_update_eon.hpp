#pragma once

#include "engine/deuteros_amiga_nested_title_records_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedTitleUpdateEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0x20d4e;
    std::uint16_t first_command = 0x36, second_command = 0x37, update_mask = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedTitleUpdateEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleUpdateEonCheckpoint checkpoint;
};

// Two calls select separate slots of the same four-slot title state.
[[nodiscard]] inline DeuterosAmigaNestedTitleUpdateEonResult
advance_deuteros_amiga_nested_title_update(
    const DeuterosAmigaNestedTitleRecordsEonCheckpoint& previous, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaNestedTitleUpdateEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_completed || !previous.generation || previous.return_address != 0x20d32
        || previous.update_mask != 0x0f
        || !matches(0x20d32, 0x1c, "cec5d3c8f91f207527f5b5d6a5df40e62c2e40802a2ff9b02c7f0547b971ef42")
        || !matches(0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(0x3faee, 14, "d03964497a1b2045b3bebcab475af56e7bcc01ab1d5c2c279753c10851e0cbdf")
        || !matches(0x3fafc, 14, "f36c34f25b1ef65ecb017d485bc3dd400b9f3df0ce94566bb0a47b69651dbfb7")
        || !matches(0x3f7be, 2, "3b2b7c6ee25e2f28a6235e273eaf13f504bd445024147ebacb878262aae90509")
        || !memory.read_linear_range(0x3f752, 1) || !memory.read_linear_range(0x3f77e, 2)
        || !memory.read_linear_range(0x3f7c2, 28)) {
        result.error = "Deuteros nested title update lacks its owned caller, records or state";
        return result;
    }
    const auto mode = memory.read_linear_range(0x3f752, 1);
    if (!mode || (*mode)[0]) {
        result.error = "Deuteros nested title update requires the clear local mode";
        return result;
    }
    const auto first = memory.read_linear_range(0x3faee, 14);
    const auto second = memory.read_linear_range(0x3fafc, 14);
    if (!first || !second || (*first)[0] & 0x80U || (*second)[0] & 0x80U) {
        result.error = "Deuteros nested title update requires positive table entries";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-nested-title-update-" + std::to_string(previous.generation)
        + std::string(scope) + "-visit-" + std::to_string(memory.revision()),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f77e, MemoryTransferElementWidth::word, 3);
    add(0x3f7be, MemoryTransferElementWidth::word, 0x0f);
    for (std::uint32_t byte = 0; byte < 14; ++byte) {
        add(0x3f7c2U + byte, MemoryTransferElementWidth::byte, (*first)[byte]);
        add(0x3f7d0U + byte, MemoryTransferElementWidth::byte, (*second)[byte]);
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.update_mask = 0x0f;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
