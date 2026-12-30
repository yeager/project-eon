#pragma once

#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"

namespace eon {

struct MillenniumDosPostGxRecordLoadCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, index = 0, buffer_segment = 0;
    std::uint32_t source_offset = 0, payload_bytes = 0;
    std::uint16_t next_address = 0x44a9;
    bool eon_owned = true, original_dos_observed = false;
    bool energy_direct = false;
    bool base_direct = false;
    bool research_status = false;
};

struct MillenniumDosPostGxRecordLoadResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxRecordLoadCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Models the bounded read-only GX record transfer. DOS results remain Eon-owned.
class MillenniumDosPostGxRecordLoadEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxRecordLoadResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
        const MillenniumDosPostGxIndexSetupCheckpoint& previous,
        const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
        std::uint16_t buffer_segment, std::uint16_t buffer_paragraphs,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
