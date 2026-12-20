#pragma once

#include "engine/deuteros_amiga_callback_separator_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackSecondFieldEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t cursor = 0, display_offset = 0, stop_before_address = 0x22c46;
    std::uint16_t position_word = 0, value = 0;
    bool eon_prepared = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackSecondFieldEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackSecondFieldEonCheckpoint checkpoint;
};

// The next inline position is followed by the restored and swapped saved
// remainder. Stop before the two-digit formatter.
[[nodiscard]] inline DeuterosAmigaCallbackSecondFieldEonResult
advance_deuteros_amiga_callback_second_field(
    const DeuterosAmigaCallbackSeparatorEonCheckpoint& previous,
    const DeuterosAmigaCallbackNumericEonCheckpoint& numeric,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackSecondFieldEonResult result;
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
    if (!previous.eon_rendered || !numeric.eon_prepared || !previous.generation
        || previous.generation != numeric.generation || previous.generation != graphics.generation
        || previous.return_address != 0x22c32
        || !matches(0x22c32, 0x1a, "66114eb3f4798123a7647cd72bfa6a4e52a110905ef711491caf898a25655257")
        || !matches(0x22bb0, 2, "4b8e265f662c2462a7f622df2438d326e063f4f6f9c3153d3ac62412422e5487")
        || !matches(0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1fe54, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f974, 4) != std::optional{previous.cursor_after}
        || !read(0x1faec, 2) || graphics.display_byte_count != 0x7d00) {
        result.error = "Deuteros callback second field lacks its owned caller or state";
        return result;
    }
    const auto word = read(0x22bb0, 2);
    if (!word) { result.error = "Deuteros callback second position is unowned"; return result; }
    const auto x = *word >> 8U, y = std::min(*word & 0xffU, 0x30U);
    const auto offset = y * 4U * 0x28U + x;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    const auto value = numeric.second_saved_long >> 16U;
    if (offset >= 0x1f40U || cursor != graphics.display_base + offset || value > 99U) {
        result.error = "Deuteros callback second field exceeds the owned display or numeric range";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-callback-second-field-" + std::to_string(previous.generation) + std::string(scope),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, *word},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1fe54},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.position_word = static_cast<std::uint16_t>(*word);
    result.checkpoint.display_offset = offset;
    result.checkpoint.cursor = cursor;
    result.checkpoint.value = static_cast<std::uint16_t>(value);
    result.checkpoint.eon_prepared = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
