#pragma once

#include "engine/deuteros_amiga_callback_copy_pass_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackCursorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t cursor = 0, display_offset = 0, stop_before_address = 0x22bf2;
    std::uint16_t position_word = 0;
    bool eon_positioned = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackCursorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackCursorEonCheckpoint checkpoint;
};

// Follow the nonzero title callback through the local color and cursor
// setters. This stops before the numeric display calculation.
[[nodiscard]] inline DeuterosAmigaCallbackCursorEonResult
advance_deuteros_amiga_callback_cursor(
    const DeuterosAmigaCallbackCopyPassEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackCursorEonResult result;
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
    if (!previous.eon_completed || !previous.generation || previous.generation != graphics.generation
        || !previous.returned.eon_returned || previous.returned.return_address != 0x20e02
        || !matches(0x20e02, 6, "0d79f433a8d430ac0940fa10ec344b529cb317360144bd458f478a9fedaf3f12")
        || !matches(0x22bca, 0x28, "44bbb6b700faa897bfe6dae35e56abf95d7c5c767c19f25082bda013b4f30856")
        || !matches(0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
        || !matches(0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732")
        || read(0x137f6, 1) != std::optional<std::uint32_t>{1}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || !read(0x1f970, 4) || !read(0x1f96c, 4) || !read(0x1faec, 2) || !read(0x1f974, 4)) {
        result.error = "Deuteros callback cursor lacks its owned code, mode or display";
        return result;
    }
    const auto word = read(0x22bae, 2);
    if (!word) { result.error = "Deuteros callback position is unowned"; return result; }
    const auto x = *word >> 8U;
    const auto y = std::min(*word & 0xffU, 0x30U);
    const auto offset = y * 4U * 0x28U + x;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (offset >= 0x1f40U || cursor != graphics.display_base + offset) {
        result.error = "Deuteros callback cursor exceeds the owned display plane";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-callback-cursor-" + std::to_string(previous.generation)
        + std::string(scope),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, *word},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.position_word = static_cast<std::uint16_t>(*word);
    result.checkpoint.display_offset = offset;
    result.checkpoint.cursor = cursor;
    result.checkpoint.eon_positioned = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
