#include "engine/millennium_dos_gx_mode4_planar.hpp"

#include <algorithm>
#include <cstddef>

namespace eon {

std::optional<MillenniumDosGxMode4PlanarImage> millennium_dos_gx_mode4_planar(
    const std::span<const std::uint8_t> pixels, const std::uint16_t width,
    const std::uint16_t height, const std::span<const std::uint8_t> translation) {
    const auto source_size = static_cast<std::uint32_t>(width) * height;
    if (!width || !height || height > 0xfffcU || source_size > 0xffffU
        || pixels.size() != source_size || translation.empty() || translation.size() > 256U
        || std::any_of(pixels.begin(), pixels.end(),
            [&](const std::uint8_t index) { return index >= translation.size(); }))
        return std::nullopt;
    const auto column_stride = (static_cast<std::uint32_t>(height) + 3U) / 4U;
    const auto plane_stride = static_cast<std::uint32_t>(width) * column_stride;
    if (!plane_stride || plane_stride > 0xffffU || plane_stride * 4U > 0x10000U)
        return std::nullopt;

    MillenniumDosGxMode4PlanarImage result;
    result.plane_stride = static_cast<std::uint16_t>(plane_stride);
    result.bytes.resize(plane_stride * 4U);
    for (std::uint32_t column = 0; column < width; ++column) {
        for (std::uint32_t row = 0; row < height; ++row) {
            const auto mapped = translation[pixels[column * height + row]];
            // Alternating columns exchange the two nibbles before plane writes.
            const auto packed = (column & 1U)
                ? static_cast<std::uint8_t>((mapped >> 4U) | (mapped << 4U)) : mapped;
            const auto byte = column * column_stride + row / 4U;
            for (std::uint32_t bit = 0; bit < 8U; ++bit) {
                if (!(packed & (1U << bit)))
                    continue;
                const auto plane = bit % 4U;
                const auto shift = 7U - 2U * (row % 4U) - bit / 4U;
                result.bytes[static_cast<std::size_t>(plane * plane_stride + byte)]
                    |= static_cast<std::uint8_t>(1U << shift);
            }
        }
    }
    return result;
}

} // namespace eon
