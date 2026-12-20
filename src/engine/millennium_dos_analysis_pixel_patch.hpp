#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_f4_label_presentation.hpp"

namespace eon {

// The $0700 output follows the Progress stream. Capture its owned EGA
// pixels after each completed digit so presentation can composite them after
// restoring and translating the label beneath them.
[[nodiscard]] inline std::optional<MillenniumDosAnalysisPixelPatch>
millennium_dos_analysis_digit_patch(const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    if (!sequence.eon_owned || sequence.original_execution_observed || !sequence.map_analysis_panel
        || !sequence.analysis_short || (sequence.analysis_phase != 7 && sequence.analysis_phase != 8))
        return std::nullopt;
    MillenniumDosAnalysisPixelPatch patch{416, 104,
        static_cast<std::uint16_t>(sequence.analysis_phase == 7 ? 16 : 32), 8, {}};
    patch.pixels.reserve(patch.width * patch.height);
    for (unsigned row = 0; row < patch.height; ++row) {
        for (unsigned col = 0; col < patch.width / 8U; ++col) {
            std::array<std::optional<std::uint8_t>, 4> planes;
            for (unsigned plane = 0; plane < 4; ++plane)
                planes[plane] = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                    static_cast<std::uint16_t>(plane), (patch.y + row) * 80U + patch.x / 8U + col});
            for (const auto& plane : planes) if (!plane) return std::nullopt;
            for (unsigned bit = 0; bit < 8; ++bit) {
                std::uint8_t color = 0;
                for (unsigned plane = 0; plane < 4; ++plane)
                    color |= static_cast<std::uint8_t>(((*planes[plane] >> (7U - bit)) & 1U) << plane);
                patch.pixels.push_back(color);
            }
        }
    }
    return patch;
}

} // namespace eon
