#pragma once

#include "engine/millennium_dos_post_gx_palette_return_eon.hpp"

namespace eon {

struct MillenniumDosPostGxBufferSetupCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, source_segment = 0, source_offset = 0;
    std::uint16_t derived_segment = 0, ax = 0, dx = 0;
    std::uint16_t next_address = 0x4497;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxBufferSetupResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxBufferSetupCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Resolves only the initial far-pointer bookkeeping at $446a. Later code
// remains outside this service's boundary.
class MillenniumDosPostGxBufferSetupEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxBufferSetupResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxPaletteReturnCheckpoint& previous,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
