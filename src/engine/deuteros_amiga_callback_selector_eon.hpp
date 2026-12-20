#pragma once

#include "engine/deuteros_amiga_nested_title_callback_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackSelectorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t branch_address = 0x20dfe, return_address = 0x20e02;
    DeuterosAmigaPostPlanarSelectorEonCheckpoint selector;
    bool eon_selected = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackSelectorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackSelectorEonCheckpoint checkpoint;
};

// Follow the callback's clear-byte branch and the next local selector only.
[[nodiscard]] inline DeuterosAmigaCallbackSelectorEonResult
advance_deuteros_amiga_callback_selector_owned(
    std::uint64_t generation, std::uint32_t stop_before_address, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackSelectorEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!generation || stop_before_address != 0x20df4
        || !matches(0x20df4, 14, "1c0be08f7d315a96d5e0c080949aeff37f299f323b1757dfdf6606506ad65a85")
        || !matches(0x20bf2, 0x3a, "775b48c1f47cc092ec97e854e51c1d8b8dfc4f26aa2aa581a2d3527a13f1c25c")
        || !matches(0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || read(0x20a0e, 1) != std::optional<std::uint32_t>{0}
        || read(0x222ae, 4) != std::optional<std::uint32_t>{0x2151a}
        || read(0x2151a, 4) != std::optional<std::uint32_t>{0x13020}
        || read(0x13020, 2) != std::optional<std::uint32_t>{1}
        || read(0x417a2, 2) != std::optional<std::uint32_t>{0xb0}
        || read(0x1f96c, 4) != std::optional<std::uint32_t>{0x1f964}) {
        result.error = "Deuteros callback selector lacks its owned clear branch or pointer chain";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-callback-selector-" + std::to_string(generation)
        + std::string(scope),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x417a2},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0xb0}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = generation;
    result.checkpoint.selector.generation = generation;
    result.checkpoint.selector.mask_address = 0x1f964;
    result.checkpoint.selector.pointer_address = 0x2151a;
    result.checkpoint.selector.word_address = 0x13020;
    result.checkpoint.selector.saved_word = 1;
    result.checkpoint.selector.descriptor = 0xb0;
    result.checkpoint.selector.d0_word = 0x5c;
    result.checkpoint.selector.eon_selected = true;
    result.checkpoint.eon_selected = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaCallbackSelectorEonResult
advance_deuteros_amiga_callback_selector(
    const DeuterosAmigaNestedTitleCallbackEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    if (!previous.eon_completed || previous.original_execution_observed)
        return {false, "Deuteros callback selector has a detached state", {}};
    return advance_deuteros_amiga_callback_selector_owned(
        previous.generation, previous.stop_before_address, memory);
}

} // namespace eon
