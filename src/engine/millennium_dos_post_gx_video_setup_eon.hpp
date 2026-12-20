#pragma once

#include "engine/millennium_dos_post_gx_mode_check_eon.hpp"
#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosPostGxVideoSetupCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0;
    std::uint16_t state_address = 0, return_ax = 0;
    std::uint8_t state_before = 0, state_after = 0, record_byte = 0;
    std::uint16_t next_interrupt = 0x0476;
    std::uint16_t bios_ax = 0x1000, bios_bx = 0, bios_cx = 16;
    std::uint16_t bios_ds = 0, bios_si = 0x0457;
    std::uint8_t mode = 4;
    bool eon_owned = true, original_bios_observed = false;
};

struct MillenniumDosPostGxVideoSetupResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxVideoSetupCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Completes the owned function-$0004 private call and stops before the
// first palette INT $10 at $0476. No BIOS result is supplied.
class MillenniumDosPostGxVideoSetupEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxVideoSetupResult execute(
        std::span<const std::uint8_t> game,
        std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosPostGxModeCheckpoint& mode,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
