#pragma once

#include "engine/millennium_dos_post_gx_video_setup_eon.hpp"
#include "data/millennium_dos_game_flow.hpp"

#include <array>

namespace eon {

// Eon's virtual BIOS preserves AX, BX, CX, DS and SI across each palette
// request. Historical BIOS register results have not been observed.
enum class MillenniumDosPaletteBiosPolicy {
    eon_preserve_loop_registers
};

struct MillenniumDosPostGxPaletteCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint8_t mode = 4;
    MillenniumDosPaletteBiosPolicy policy = MillenniumDosPaletteBiosPolicy::eon_preserve_loop_registers;
    std::array<MillenniumDosEgaPaletteRegisterWrite, 16> writes{};
    std::uint16_t caller_continuation = 0xd1c3;
    std::uint16_t final_cx = 0, final_si = 0x0466, final_bx = 0;
    bool eon_owned = true, original_bios_observed = false;
};

struct MillenniumDosPostGxPaletteResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxPaletteCheckpoint checkpoint;
};

// Applies the explicitly selected Eon BIOS policy to the bounded palette
// loop and returns its virtual attribute-register writes. Stops at $d1c3.
class MillenniumDosPostGxPaletteEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxPaletteResult execute(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxVideoSetupCheckpoint& setup,
        const NativeRuntimeMemory& memory,
        MillenniumDosPaletteBiosPolicy policy);
};

} // namespace eon
