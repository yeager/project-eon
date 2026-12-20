#pragma once

#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"

namespace eon {

struct MillenniumDosPostGxChangedDispatchCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, prior_ax = 0, ax = 0;
    std::uint16_t next_call = 0xd518, next_target = 0x0124;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxChangedDispatchResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxChangedDispatchCheckpoint checkpoint;
};

// Resolves the admitted changed-value branch up to its first video call.
// The private driver's return remains outside this continuation.
class MillenniumDosPostGxChangedDispatchEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxChangedDispatchResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxEgaReturnCheckpoint& previous,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
