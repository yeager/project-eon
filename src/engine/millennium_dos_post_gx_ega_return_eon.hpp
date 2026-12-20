#pragma once

#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"

namespace eon {

struct MillenniumDosPostGxEgaReturnCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, ax = 0, previous_value = 0, next_instruction = 0;
    bool value_changed = false, previous_initialized_from_image = false;
    bool eon_owned = true, original_execution_observed = false;
};

struct MillenniumDosPostGxEgaReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxEgaReturnCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Models the handler and wrapper return to $5b85, then the bounded game
// comparison. Stops before the game's RET or the jump target, whose caller
// frame and subsequent state are outside this continuation. On the first
// admitted return, an entirely unowned $55ac may be initialized from the
// executable image by Eon policy. This is not an observed DOS memory value.
class MillenniumDosPostGxEgaReturnEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxEgaReturnResult execute_game_comparison(
        std::span<const std::uint8_t> game, std::uint64_t generation, std::uint16_t game_segment,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxEgaReturnResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
        const MillenniumDosPostGxEgaCopyCheckpoint& copy,
        const NativeRuntimeMemory& memory);
};

} // namespace eon
