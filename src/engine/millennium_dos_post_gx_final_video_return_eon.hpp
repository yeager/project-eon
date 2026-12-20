#pragma once

#include "engine/millennium_dos_post_gx_changed_video_return_eon.hpp"

namespace eon {

struct MillenniumDosPostGxFinalVideoReturnCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, driver_segment = 0, returned_ax = 0;
    std::uint16_t next_address = 0xd52b;
    bool eon_owned = true, original_interrupt_observed = false;
    std::uint16_t driver_boundary = 0;
};

struct MillenniumDosPostGxFinalVideoReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxFinalVideoReturnCheckpoint checkpoint;
};

// Resolves the second EGA call and stops before the caller's local RET.
class MillenniumDosPostGxFinalVideoReturnEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxFinalVideoReturnResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosPostGxChangedVideoReturnCheckpoint& previous,
        const MillenniumDosVideoDriverEonCheckpoint& driver, const NativeRuntimeMemory& memory);
};

} // namespace eon
