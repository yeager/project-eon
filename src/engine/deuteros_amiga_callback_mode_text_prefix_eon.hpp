#pragma once

#include "engine/deuteros_amiga_callback_mode_dispatch_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaCallbackModeTextPrefixEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stream_address = 0, next_address = 0, cursor = 0;
    std::uint32_t source_offset = 0, source_size = 0;
    std::string_view text_key;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackModeTextPrefixEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackModeTextPrefixEonCheckpoint checkpoint;
};

// Admit the selected stream's mask and position controls only. The first
// visible glyph remains pending localization and is never drawn here.
[[nodiscard]] inline DeuterosAmigaCallbackModeTextPrefixEonResult
advance_deuteros_amiga_callback_mode_text_prefix(
    const DeuterosAmigaCallbackModeDispatchEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackModeTextPrefixEonResult result;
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
        for (const auto b : *bytes) value = (value << 8U) | b;
        return value;
    };
    if (!previous.eon_applied || !previous.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x1fbaa
        || (previous.stream_address != 0x1c7f2 && previous.stream_address != 0x1c7ec)
        || !matches(previous.stream_address, 7, "dc67ab9927f8ba13a65eb0d62b2c23fd4d3e9313b92ec4077ba7ef8c96fd3a8e")
        || !matches(0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(0x1f9b8, 26, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(0x1fb00, 58, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || graphics.display_byte_count != 0x7d00) {
        result.error = "Deuteros title text prefix lacks owned controls or display"; return result;
    }
    const auto next_glyph = read(previous.stream_address + 7U, 1);
    const bool french = previous.stream_address == 0x1c7f2;
    if (!matches(previous.stream_address + 7U, french ? 28 : 27, french
        ? "ba678a1601ea48d2c56d2d1d249dad673ee5d5d960705c509141296fb74b8cee"
        : "47fab72346c8962545edd2d15279bd0fc07eb48528c0ec0d6485f08350a6e08f")) {
        result.error = "Deuteros title credit lacks its owned source bytes"; return result;
    }
    const auto offset = 0xa0U;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (!next_glyph || *next_glyph < 0x20 || cursor != graphics.display_base + offset
        || !memory.read_linear_range(0x1f96c, 12) || !memory.read_linear_range(0x1f98c, 1)) {
        result.error = "Deuteros title text cursor or next glyph is unowned"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-callback-mode-text-prefix-"
        + std::to_string(previous.generation), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.stream_address = previous.stream_address;
    result.checkpoint.next_address = previous.stream_address + 7U;
    result.checkpoint.cursor = cursor;
    result.checkpoint.source_offset = french ? 79735 : 90097;
    result.checkpoint.source_size = french ? 28 : 27;
    result.checkpoint.text_key = french ? "deuteros.amiga.title.credit-french" : "deuteros.amiga.title.credit-german";
    result.checkpoint.eon_applied = true; result.accepted = true;
    return result;
}

} // namespace eon
