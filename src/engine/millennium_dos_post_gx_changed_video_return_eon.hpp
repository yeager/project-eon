#pragma once

#include "engine/millennium_dos_post_gx_changed_dispatch_eon.hpp"
#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"

namespace eon {

struct MillenniumDosPostGxChangedVideoReturnCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0, returned_ax = 0, ax = 0;
    std::uint16_t next_call = 0xd528, next_target = 0x0124;
    bool eon_owned = true, original_interrupt_observed = false;
};

struct MillenniumDosPostGxChangedVideoReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxChangedVideoReturnCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Models the EGA function-$21 return and prepares the next video call.
class MillenniumDosPostGxChangedVideoReturnEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxChangedVideoReturnResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosPostGxChangedDispatchCheckpoint& previous,
        const MillenniumDosVideoDriverEonCheckpoint& driver, const NativeRuntimeMemory& memory);
};

} // namespace eon
