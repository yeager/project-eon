#pragma once

#include "engine/millennium_dos_research_secondary_services.hpp"
#include "engine/millennium_dos_file_panel_mcga.hpp"

namespace eon {

// $b7c4 uses the same $4d36 path as the MCGA file panels, with
// descriptor $12 at $4a5a. The screen copy is skipped.
[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_target_preview_mcga(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> video, std::uint16_t vs) {
    return draw_millennium_dos_mcga_file_panel_rectangle(game,memory,vga,prior,video,vs);
}

} // namespace eon
