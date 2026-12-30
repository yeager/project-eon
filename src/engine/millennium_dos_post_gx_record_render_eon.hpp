#pragma once

#include "engine/millennium_dos_post_gx_record_load_eon.hpp"

namespace eon {

struct MillenniumDosPostGxRecordRenderCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, decoded_segment = 0, planar_segment = 0, index = 0;
    std::uint16_t width = 0, height = 0, plane_stride = 0;
    std::uint16_t next_address = 0x5b3a;
    bool mcga = false;
    bool eon_owned = true, original_execution_observed = false;
    bool energy_direct = false;
    bool base_direct = false;
    bool research_status = false;
};

struct MillenniumDosPostGxRecordRenderResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxRecordRenderCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Render the admitted first type-2 record into the two owned DOS buffers.
// The display-driver call after this return remains a separate boundary.
class MillenniumDosPostGxRecordRenderEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxRecordRenderResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
        const MillenniumDosPostGxRecordLoadCheckpoint& loaded,
        std::uint16_t decoded_segment, std::uint16_t decoded_paragraphs,
        std::uint16_t planar_segment, std::uint16_t planar_paragraphs,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
