#pragma once

#include "engine/millennium_dos_post_gx_palette_eon.hpp"

namespace eon {

struct MillenniumDosPostGxPaletteReturnCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint16_t ax = 0, ds = 0, es = 0;
    std::uint16_t next_call = 0xd39d, next_target = 0x446a;
    bool eon_owned = true, original_bios_observed = false;
};

struct MillenniumDosPostGxPaletteReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxPaletteReturnCheckpoint checkpoint;
};

// Completes the mode-4 local return after the Eon palette loop and stops
// before the caller's next call. The mode-2 video-segment store is skipped.
class MillenniumDosPostGxPaletteReturnEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxPaletteReturnResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxPaletteCheckpoint& palette,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
