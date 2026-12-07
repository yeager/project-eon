#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_four_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumDosVirtualVgaEonPaletteProvenance : std::uint8_t {
    eon_virtual_vga_palette_service,
};

struct MillenniumDosVirtualVgaEonRgb6 {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    constexpr bool operator==(const MillenniumDosVirtualVgaEonRgb6&) const = default;
};

struct MillenniumDosVirtualVgaEonPaletteWrite {
    std::uint16_t bios_instruction_address = 0x046d;
    std::uint16_t source_address = 0;
    std::uint8_t register_index = 0;
    MillenniumDosVirtualVgaEonRgb6 color;
    constexpr bool operator==(const MillenniumDosVirtualVgaEonPaletteWrite&) const = default;
};

struct MillenniumDosVirtualVgaEonDosBoundary {
    std::uint16_t instruction_address = 0x1b26;
    std::uint16_t return_address = 0x1b28;
    std::uint8_t interrupt_number = 0x21;
    std::uint8_t ah = 0x4a;
    std::uint8_t al = 0x01;
    std::uint16_t bx = 0x1000;
    std::uint16_t es = 0;
    bool carry_known = false;
};

struct MillenniumDosVirtualVgaEonPaletteCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVirtualVgaEonPaletteProvenance service_provenance =
        MillenniumDosVirtualVgaEonPaletteProvenance::eon_virtual_vga_palette_service;
    MillenniumDosVideoDriverEonProvenance provenance =
        MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint16_t driver_segment = 0;
    std::uint16_t title_segment = 0;
    std::string title_sha256;
    std::string palette_sha256;
    std::array<MillenniumDosVirtualVgaEonRgb6, 16> palette{};
    std::array<MillenniumDosVirtualVgaEonPaletteWrite, 16> writes{};
    std::size_t request_count = 0;
    std::size_t remaining_loop_iterations_executed = 0;
    std::vector<MillenniumDosVideoFunctionFourEonMemoryEffect> memory_effects;
    std::optional<MillenniumDosVirtualVgaEonDosBoundary> next_dos_boundary;
    bool eon_palette_updated = false;
    bool sdl_renderer_applied = false;
    bool original_bios_observed = false;
    bool observer_api_advanced = false;
};

struct MillenniumDosVirtualVgaEonPaletteResult {
    bool accepted = false;
    std::string error;
    MillenniumDosVirtualVgaEonPaletteCheckpoint checkpoint;
};

// Models Eon's own AH=$10/AL=$10 palette update for the admitted mode-one
// TITLES.EXE path. It reads the exact loaded palette bytes, executes the
// remaining local loop and stops before DOS INT $21 allocation.
class MillenniumDosVirtualVgaEonPaletteService final {
public:
    [[nodiscard]] MillenniumDosVirtualVgaEonPaletteResult execute(
        std::span<const std::uint8_t> exact_driver_bytes,
        std::span<const std::uint8_t> exact_title_bytes,
        std::span<const std::uint8_t> loaded_palette_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
        const MillenniumDosVideoFunctionFourEonCheckpoint& function_four) const;
};

} // namespace eon
