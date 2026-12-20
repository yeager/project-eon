#pragma once

#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

struct MillenniumDosPostGxLocalReturnCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, ax = 0, caller_call = 0xd3a3;
    std::uint16_t return_address = 0xd3a6, next_call = 0xd3a6, next_target = 0x6178;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxLocalReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxLocalReturnCheckpoint checkpoint;
};

// Resolves the balanced local return to the admitted caller. The next call
// remains pending, and no historical stack contents are asserted.
class MillenniumDosPostGxLocalReturnEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxLocalReturnResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxFinalVideoReturnCheckpoint& previous,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
