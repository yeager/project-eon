#pragma once

#include "engine/millennium_dos_map_high_gx_geometry.hpp"

namespace eon {

// $a1a2 and $a1c5 use the ordinary $55b0 descriptor table.
// The two type-2 GX.LIB records have these row/column dimensions.
[[nodiscard]] inline constexpr std::optional<MillenniumDosMapHighGxGeometry>
millennium_dos_base_status_gx_geometry(std::uint16_t index) {
    if (index == 0x8b) return MillenniumDosMapHighGxGeometry{96, 36, 123, 128};
    if (index == 0x6c) return MillenniumDosMapHighGxGeometry{96, 36, 124, 128};
    return std::nullopt;
}

[[nodiscard]] inline constexpr std::optional<MillenniumDosMapHighGxGeometry>
millennium_dos_map_or_base_status_gx_geometry(std::uint16_t index) {
    const auto map = millennium_dos_map_high_gx_geometry(index);
    return map ? map : millennium_dos_base_status_gx_geometry(index);
}

} // namespace eon
