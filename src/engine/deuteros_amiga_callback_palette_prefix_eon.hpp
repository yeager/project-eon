#pragma once

#include "engine/deuteros_amiga_callback_guard_value_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackPalettePrefixEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source = 0x1bf38, destination = 0x1c078, count = 42;
    std::uint32_t stop_before_address = 0x371c0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackPalettePrefixEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackPalettePrefixEonCheckpoint checkpoint;
};

// Convert the 42 live source words into four-bit palette components.
// The following nested palette generation is a separate boundary.
[[nodiscard]] inline DeuterosAmigaCallbackPalettePrefixEonResult
advance_deuteros_amiga_callback_palette_prefix(
    const DeuterosAmigaCallbackGuardValueEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackPalettePrefixEonResult result;
    const auto code = memory.read_linear_range(0x371a4, 0x1c);
    const auto source = memory.read_linear_range(0x1bf38, 42 * 2);
    if (!previous.eon_applied || !previous.generation || previous.stop_before_address != 0x371a4
        || !code || to_hex(sha256(*code)) !=
            "7755a8ba2c167e76db22c3edea38d26e253e059d720ea556e7c8037d3670e753"
        || !source) {
        result.error = "Deuteros callback palette prefix lacks its owned code or source";
        return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-callback-palette-prefix-"
        + std::to_string(previous.generation), true, {}};
    for (std::uint32_t i = 0; i < 42; ++i) {
        const auto word = (static_cast<std::uint32_t>((*source)[2 * i]) << 8U) | (*source)[2 * i + 1U];
        batch.effects.push_back({i + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c078U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (word >> 5U) & 0x0fU});
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
