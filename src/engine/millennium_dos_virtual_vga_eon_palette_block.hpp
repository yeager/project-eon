#pragma once

#include "engine/millennium_dos_title_library_read_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace eon {

struct MillenniumDosVirtualVgaEonPaletteBlockColor {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    constexpr bool operator==(const MillenniumDosVirtualVgaEonPaletteBlockColor&) const = default;
};

struct MillenniumDosVirtualVgaEonPaletteBlockWrite {
    std::uint8_t index = 0;
    std::uint16_t source_offset = 0;
    MillenniumDosVirtualVgaEonPaletteBlockColor color;
    constexpr bool operator==(const MillenniumDosVirtualVgaEonPaletteBlockWrite&) const = default;
};

struct MillenniumDosVirtualVgaEonPaletteBlockCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t title_segment = 0;
    std::uint16_t instruction_address = 0x0fd8;
    std::uint16_t bios_return_address = 0x0fda;
    std::uint16_t next_boundary = 0x1bef;
    std::uint16_t ax = 0x1012;
    std::uint16_t bx = 0;
    std::uint16_t cx = 0x00ff;
    std::uint16_t dx = 0x014c;
    std::uint16_t es = 0;
    std::array<std::optional<MillenniumDosVirtualVgaEonPaletteBlockColor>, 256> palette{};
    std::vector<MillenniumDosVirtualVgaEonPaletteBlockWrite> writes;
    std::array<std::pair<std::uint16_t, std::uint16_t>, 2> local_register_effects{{
        {0x0fdb, 0}, {0x0fdd, 0}}};
    bool exact_request_admitted = false;
    bool exact_loaded_palette_admitted = false;
    bool exact_local_return_admitted = false;
    bool eon_palette_updated = false;
    bool local_return_executed = false;
    bool original_bios_observed = false;
    bool observer_api_advanced = false;
    bool sdl_renderer_applied = false;
};

struct MillenniumDosVirtualVgaEonPaletteBlockResult {
    bool accepted = false;
    std::string error;
    MillenniumDosVirtualVgaEonPaletteBlockCheckpoint checkpoint;
};

// Models Eon's own virtual VGA DAC operation for the exact loaded MCGA
// request. It updates indices 0..254 and keeps index 255 untouched/unknown.
class MillenniumDosVirtualVgaEonPaletteBlockService final {
public:
    [[nodiscard]] MillenniumDosVirtualVgaEonPaletteBlockResult execute(
        std::span<const std::uint8_t> exact_title_bytes,
        std::span<const std::uint8_t> loaded_palette_bytes,
        const MillenniumDosTitleLibraryReadEonCheckpoint& library_read,
        const MillenniumDosVirtualVgaEonCheckpoint& virtual_vga) const;
};

} // namespace eon
