#pragma once

#include "engine/deuteros_amiga_nested_title_state_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedTitleCallbackEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t first_pointer = 0x19d6a, second_pointer = 0x19d84;
    std::uint32_t stop_before_address = 0x20df4;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedTitleCallbackEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleCallbackEonCheckpoint checkpoint;
};

// Initialize the local pointer slots, flags and callback state. The next
// conditional branch is left pending until its live input is established.
[[nodiscard]] inline DeuterosAmigaNestedTitleCallbackEonResult
advance_deuteros_amiga_nested_title_callback_owned(
    std::uint64_t generation, std::uint32_t stop_before_address, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaNestedTitleCallbackEonResult result;
    const auto code = memory.read_linear_range(0x20d62, 0x92);
    if (!generation || stop_before_address != 0x20d62
        || !code || to_hex(sha256(*code)) !=
            "1fade4d62cf249a109b5bf01b495dfea32f3532b19de827da3f842057d0880dc") {
        result.error = "Deuteros nested title callback lacks its owned initialization prefix";
        return result;
    }
    struct Write { std::uint32_t address, value; MemoryTransferElementWidth width; std::size_t size; };
    using Width = MemoryTransferElementWidth;
    static constexpr std::array<Write, 16> writes{{
        {0x19d12, 0x19d6a, Width::longword, 4}, {0x19d16, 0x19d84, Width::longword, 4},
        {0x19d44, 0x19d84, Width::longword, 4}, {0x19d1a, 0, Width::byte, 1},
        {0x19d1c, 0xc8, Width::byte, 1}, {0x19d1e, 0x19dc6, Width::longword, 4},
        {0x19d24, 0x19dfc, Width::longword, 4}, {0x19d3c, 0x19e04, Width::longword, 4},
        {0x19d34, 0x19e04, Width::longword, 4}, {0x19d22, 1, Width::byte, 1},
        {0x19d2c, 0x19e0a, Width::longword, 4}, {0x19d48, 0, Width::byte, 1},
        {0x20a10, 0, Width::byte, 1}, {0x20a12, 0, Width::word, 2},
        {0x137f6, 1, Width::byte, 1}, {0x222ae, 0x2151a, Width::longword, 4}
    }};
    NativeRuntimeEffectBatch effects{"deuteros-nested-title-callback-" + std::to_string(generation)
        + std::string(scope) + "-visit-" + std::to_string(memory.revision()),
        true, {}};
    for (const auto& write : writes) {
        if (!memory.read_linear_range(write.address, write.size)) {
            result.error = "Deuteros nested title callback has an unowned destination";
            return result;
        }
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, write.address}, write.width,
            NativeRuntimeByteOrder::big_endian, write.value});
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = generation;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaNestedTitleCallbackEonResult
advance_deuteros_amiga_nested_title_callback(
    const DeuterosAmigaNestedTitleStateEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    if (!previous.eon_completed || previous.original_execution_observed)
        return {false, "Deuteros nested title callback has a detached state", {}};
    return advance_deuteros_amiga_nested_title_callback_owned(
        previous.generation, previous.stop_before_address, memory);
}

} // namespace eon
