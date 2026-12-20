#include "platform/atari_st_frame.hpp"

namespace eon {

std::optional<AtariStRgbaFrame> decode_atari_st_colour_frame(
    const AtariStColourMode mode, const std::span<const std::uint8_t> screen,
    const std::array<std::uint16_t, 16>& palette) {
    if (screen.size() != 32000
        || (mode != AtariStColourMode::low && mode != AtariStColourMode::medium))
        return std::nullopt;
    const unsigned planes = mode == AtariStColourMode::low ? 4 : 2;
    const unsigned width = mode == AtariStColourMode::low ? 320 : 640;
    AtariStRgbaFrame frame{width, 200, std::vector<std::uint8_t>(width * 200 * 4)};
    const auto expand = [](const unsigned component) {
        return static_cast<std::uint8_t>((component << 5) | (component << 2) | (component >> 1));
    };
    for (unsigned group = 0; group < width * 200 / 16; ++group) {
        const auto offset = group * planes * 2;
        for (unsigned bit = 0; bit < 16; ++bit) {
            unsigned index = 0;
            for (unsigned plane = 0; plane < planes; ++plane) {
                const auto byte = screen[offset + plane * 2 + bit / 8];
                index |= ((byte >> (7 - bit % 8)) & 1U) << plane;
            }
            const auto colour = palette[index];
            const auto pixel = (group * 16 + bit) * 4;
            frame.rgba[pixel] = expand((colour >> 8) & 7);
            frame.rgba[pixel + 1] = expand((colour >> 4) & 7);
            frame.rgba[pixel + 2] = expand(colour & 7);
            frame.rgba[pixel + 3] = 255;
        }
    }
    return frame;
}

} // namespace eon
