#pragma once

#include "engine/millennium_dos_post_gx_buffer_setup_eon.hpp"

namespace eon {

struct MillenniumDosPostGxBufferReturnCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, ax = 0, ds = 0, es = 0;
    std::uint16_t next_call = 0xd3a3, next_target = 0x5b1f;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxBufferReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxBufferReturnCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Completes only the segment bookkeeping and return at $4497.
class MillenniumDosPostGxBufferReturnEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxBufferReturnResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxBufferSetupCheckpoint& previous,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
