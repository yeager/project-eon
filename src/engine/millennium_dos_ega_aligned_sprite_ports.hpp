#pragma once

#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"

namespace eon {

// $09fe full-byte aligned path. The row loop reissues GC bit mask
// at $0a29; the map mask is issued once per plane at $0a0d.
[[nodiscard]] inline std::vector<MillenniumDosPostGxEgaPortWrite>
millennium_dos_ega_aligned_sprite_ports(std::uint16_t height,
    std::uint8_t first_mask, std::uint8_t second_mask) {
    std::vector<MillenniumDosPostGxEgaPortWrite> ports;
    if (!height) return ports;
    ports.reserve(8U + 4U * height * 3U);
    ports.push_back({0x08ce, 0x03ce, 0x1803});
    for (std::uint16_t plane = 0; plane < 4; ++plane) {
        ports.push_back({0x0a0d, 0x03c4,
            static_cast<std::uint16_t>(((1U << plane) << 8U) | 2U)});
        for (std::uint16_t row = 0; row < height; ++row) {
            if (first_mask != 0xff)
                ports.push_back({0x0a21, 0x03ce, static_cast<std::uint16_t>((static_cast<unsigned>(first_mask) << 8U) | 8U)});
            ports.push_back({0x0a29, 0x03ce, 0xff08});
            if (second_mask)
                ports.push_back({0x0a3c, 0x03ce, static_cast<std::uint16_t>((static_cast<unsigned>(second_mask) << 8U) | 8U)});
        }
    }
    ports.push_back({0x09f2, 0x03ce, 0x0003});
    ports.push_back({0x09f6, 0x03ce, 0xff08});
    ports.push_back({0x09fc, 0x03c4, 0x0f02});
    return ports;
}

} // namespace eon
