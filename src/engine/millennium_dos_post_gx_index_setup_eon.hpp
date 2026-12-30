#pragma once

#include "engine/millennium_dos_post_gx_buffer_return_eon.hpp"

namespace eon {

struct MillenniumDosPostGxSequenceCheckpoint;

struct MillenniumDosPostGxIndexSetupCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, index = 0, count = 0, scaled_offset = 0;
    std::uint16_t next_call = 0x5b37, next_target = 0x44a6;
    bool eon_owned = true, original_execution_observed = false;
    bool energy_direct = false;
    bool base_direct = false;
    bool research_status = false;
};

struct MillenniumDosPostGxIndexSetupResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxIndexSetupCheckpoint checkpoint;
};

// Resolves only the bounded index check and six-byte stride calculation.
class MillenniumDosPostGxIndexSetupEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxIndexSetupResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxBufferReturnCheckpoint& previous,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxIndexSetupResult execute_sequence(
        std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& previous,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
