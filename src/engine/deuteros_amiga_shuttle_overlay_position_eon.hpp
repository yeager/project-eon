#pragma once

#include <cstdint>

namespace eon {

// $1fb00 multiplies the stream's row byte by 4 * $28 and adds
// the column byte. $1fc22 advances glyph rows by $28 bytes. The
// display has $28 bytes per raster row, so stream rows are four
// raster lines apart. Coordinates here describe the owned surface.
struct DeuterosShuttleOverlayPositionEon {
    std::uint16_t x, y;
};

[[nodiscard]] constexpr DeuterosShuttleOverlayPositionEon
deuteros_shuttle_overlay_position_eon(std::uint32_t stream_row, std::uint32_t column) {
    return {static_cast<std::uint16_t>(column * 8U),
        static_cast<std::uint16_t>(stream_row * 4U)};
}

} // namespace eon
