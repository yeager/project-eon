#pragma once

#include "engine/millennium_dos_research_status_sprite_geometry.hpp"

namespace eon {

// $091e/$0930/$0944 in EGA640.BIN use the low two bits of X XOR
// the driver descriptor word at $4360. Display Y at $435a is distinct.
struct MillenniumDosResearchStatusEgaRoute {
    bool unaligned = false;
    std::uint8_t first_mask = 0, second_mask = 0;
    // The existing unaligned copy service excludes a full first mask.
    bool existing_unaligned_copy_supported = false;
};

[[nodiscard]] inline std::optional<MillenniumDosResearchStatusEgaRoute>
millennium_dos_research_status_ega_route(std::uint16_t index, std::uint16_t driver_y) {
    const auto g = millennium_dos_research_status_sprite_geometry(index);
    if (!g) return std::nullopt;
    const auto phase = static_cast<unsigned>(g->x & 3U);
    const auto shift = ((phase + g->columns) * 2U) & 6U;
    MillenniumDosResearchStatusEgaRoute route;
    route.unaligned = ((g->x ^ driver_y) & 3U) != 0;
    route.first_mask = static_cast<std::uint8_t>(0xffU >> (phase * 2U));
    route.second_mask = static_cast<std::uint8_t>(~(0xffU >> shift));
    route.existing_unaligned_copy_supported = route.unaligned && route.first_mask != 0xffU;
    return route;
}

// This is an advance guard for the source-bound bridge. The actual driver
// alignment and entry receipts must still be checked before copying pixels.
} // namespace eon
