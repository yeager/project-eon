#pragma once

#include "engine/millennium_dos_post_gx_record_render_eon.hpp"

namespace eon {

struct MillenniumDosPostGxCallerPreparationCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, index = 0, ax = 0;
    std::uint16_t next_call = 0x5b82, next_target = 0x0124;
    bool eon_owned = true, original_execution_observed = false;
    bool energy_direct = false;
    bool research_status = false;
};

struct MillenniumDosPostGxCallerPreparationResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxCallerPreparationCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Prepare the next caller only for the admitted first rendered record.
class MillenniumDosPostGxCallerPreparationEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxCallerPreparationResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxRecordRenderCheckpoint& rendered,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
