#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace eon {

// $55b0 descriptors and GX.LIB record headers for the $7a99 map tail.
// The game and library are independently SHA-256 admitted by the bridge
// and record loader. Dimensions follow the source's row/column order.
struct MillenniumDosMapHighGxGeometry {
    std::uint16_t x, y, rows, columns;
    constexpr std::uint16_t plane_stride() const {
        return static_cast<std::uint16_t>(rows * ((columns + 3U) / 4U));
    }
    constexpr std::uint16_t destination() const {
        return static_cast<std::uint16_t>(y * 80U + x / 4U);
    }
    constexpr std::uint16_t row_bytes() const {
        return static_cast<std::uint16_t>((columns + (x & 3U) + 3U) / 4U);
    }
    constexpr bool aligned() const { return (x & 3U) == 0; }
    constexpr bool trailing_mask() const { return aligned() && (columns & 3U) != 0; }
};

inline constexpr std::optional<MillenniumDosMapHighGxGeometry>
millennium_dos_map_high_gx_geometry(const std::uint16_t index) {
    // $5a7b selects these $5b04 descriptors for docked probe appearance 1/2.
    if (index == 0x7c) return MillenniumDosMapHighGxGeometry{32, 95, 26, 107};
    if (index == 0x7d) return MillenniumDosMapHighGxGeometry{32, 81, 40, 107};
    // $8180's optional resource graphic has an aligned $55b0 descriptor.
    if (index == 0x70) return MillenniumDosMapHighGxGeometry{96, 143, 27, 64};
    // Research fallback selects GX $4a from selector zero. Its $576c
    // descriptor is (1,109,0); GX.LIB record $232a0 has a 72 by 120
    // type-2 header, SHA-256
    // 5db2a1dde7ac534eff5b8f4bdcf67bdcd5186975be26707208f163eb6287c8db.
    if (index == 0x4a) return MillenniumDosMapHighGxGeometry{1, 109, 72, 120};
    // Research selector $0b selects GX $55. Descriptor $57ae is
    // (1,109,0); record $27c9a is type 2 with dimensions 72 by 120.
    if (index == 0x55) return MillenniumDosMapHighGxGeometry{1, 109, 72, 120};
    // Research's $7f5e→$5abb selects GX $57 for the admitted $0d
    // record selector. Its $55b0 descriptor is (1,109,0), and the
    // independently hashed GX.LIB header specifies 72 by 120.
    if (index == 0x57) return MillenniumDosMapHighGxGeometry{1, 109, 72, 120};
    // Research list mode 1 calls GX $68 through $4c89/$4cb3.
    // $5820 supplies (48,43,0); GX.LIB record $34b78 is 76 by 128.
    if (index == 0x68) return MillenniumDosMapHighGxGeometry{48, 43, 76, 128};
    constexpr std::array<MillenniumDosMapHighGxGeometry, 16> records{{
        {148,107,16,22}, {148,105,20,24}, {148,105,19,24}, {147,106,18,26},
        {148,105,19,24}, {136,101,27,48}, {146,105,19,27}, {146,105,19,27},
        {148,107,17,24}, {146,106,18,28}, {148,107,15,25}, {148,111,9,23},
        {8,70,57,72}, {8,70,57,72}, {8,70,59,73}, {8,70,64,72}
    }};
    if (index < 56 || index > 71) return std::nullopt;
    return records[index - 56U];
}

} // namespace eon
