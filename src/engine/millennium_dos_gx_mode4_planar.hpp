#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct MillenniumDosGxMode4PlanarImage {
    std::uint16_t plane_stride = 0;
    std::vector<std::uint8_t> bytes;
};

// Converts the column-major decoded source using the caller-owned GX table.
// The four planes are consecutive. Each column occupies ceil(height / 4) bytes
// per plane. The table may contain only its initialized prefix. Every pixel
// must index that prefix. Invalid descriptors and lookups are rejected.
[[nodiscard]] std::optional<MillenniumDosGxMode4PlanarImage>
millennium_dos_gx_mode4_planar(std::span<const std::uint8_t> pixels,
    std::uint16_t width, std::uint16_t height,
    std::span<const std::uint8_t> translation);

} // namespace eon
