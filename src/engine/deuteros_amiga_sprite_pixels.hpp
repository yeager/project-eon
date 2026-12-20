#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// Eon presentation of sprite pair zero from the admitted LoadRGB4 table.
// The transparent code remains transparent. This does not model Copper/DMA.
[[nodiscard]] constexpr std::array<std::array<std::uint8_t, 4>, 4>
deuteros_amiga_eon_sprite_palette(const std::array<std::uint16_t, 20>& rgb4) noexcept {
    std::array<std::array<std::uint8_t, 4>, 4> result{};
    for (std::size_t code = 1; code < result.size(); ++code) {
        const auto color = rgb4[16U + code];
        result[code] = {static_cast<std::uint8_t>(((color >> 8U) & 15U) * 17U),
            static_cast<std::uint8_t>(((color >> 4U) & 15U) * 17U),
            static_cast<std::uint8_t>((color & 15U) * 17U), 255};
    }
    return result;
}

// Decode the twelve two-plane rows following a SimpleSprite control pair.
[[nodiscard]] constexpr std::optional<std::array<std::uint32_t, 12>>
decode_deuteros_amiga_sprite_rows(std::span<const std::uint8_t> image) {
    if (image.size() < 4U + 12U * 4U) return std::nullopt;
    std::array<std::uint32_t, 12> rows{};
    for (unsigned y = 0; y < rows.size(); ++y) {
        const auto offset = 4U + y * 4U;
        const unsigned p0 = (static_cast<unsigned>(image[offset]) << 8U) | image[offset + 1U];
        const unsigned p1 = (static_cast<unsigned>(image[offset + 2U]) << 8U) | image[offset + 3U];
        for (unsigned x = 0; x < 16; ++x) {
            const auto bit = 15U - x;
            rows[y] = (rows[y] << 2U) | ((p0 >> bit) & 1U) | (((p1 >> bit) & 1U) << 1U);
        }
    }
    return rows;
}

// The packed rows store the leftmost two-bit pixel in the high bits.
// Out-of-range positions are transparent, including the shift-width boundary.
[[nodiscard]] constexpr std::uint8_t deuteros_amiga_sprite_pixel(
    const std::uint32_t row, const std::size_t column) noexcept {
    if (column >= 16U) return 0;
    return static_cast<std::uint8_t>((row >> ((15U - column) * 2U)) & 3U);
}

} // namespace eon
