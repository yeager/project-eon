#include "platform/atari_st_frame.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <vector>

int main() {
    std::vector<std::uint8_t> screen(32000);
    std::array<std::uint16_t, 16> palette{};
    palette[1] = 0x0700;
    palette[2] = 0x0070;
    palette[4] = 0x0007;
    palette[8] = 0x0472;
    palette[15] = 0x0777;
    // The first four plane words select indices 1, 2, 4 and 8 at x=0..3.
    screen[0] = 0x80;
    screen[2] = 0x40;
    screen[4] = 0x20;
    screen[6] = 0x10;
    // Last pixel of the first word group, first pixel of the next group,
    // and the first pixel of the next scanline.
    for (unsigned plane = 0; plane < 4; ++plane) {
        screen[plane * 2 + 1] = 1;
        screen[8 + plane * 2] = 0x80;
        screen[160 + plane * 2] = 0x80;
    }
    const auto low = eon::decode_atari_st_colour_frame(eon::AtariStColourMode::low, screen, palette);
    assert(low && low->width == 320 && low->height == 200 && low->rgba.size() == 256000);
    const auto pixel = [&](unsigned x, unsigned y) {
        const auto i = (y * low->width + x) * 4;
        return std::array<std::uint8_t, 4>{low->rgba[i], low->rgba[i+1], low->rgba[i+2], low->rgba[i+3]};
    };
    using Pixel = std::array<std::uint8_t, 4>;
    assert(pixel(0, 0) == (Pixel{255,0,0,255}));
    assert(pixel(1, 0) == (Pixel{0,255,0,255}));
    assert(pixel(2, 0) == (Pixel{0,0,255,255}));
    assert(pixel(3, 0) == (Pixel{146,255,73,255}));
    assert(pixel(4, 0) == (Pixel{0,0,0,255}));
    assert(pixel(15, 0) == (Pixel{255,255,255,255}));
    assert(pixel(16, 0) == (Pixel{255,255,255,255}));
    assert(pixel(0, 1) == (Pixel{255,255,255,255}));
    screen[31999] = 1;
    palette[8] = 0xf472; // Unused bits do not affect the RGB components.
    const auto last = eon::decode_atari_st_colour_frame(eon::AtariStColourMode::low, screen, palette);
    assert(last && last->rgba[255996] == 146 && last->rgba[255997] == 255
        && last->rgba[255998] == 73 && last->rgba[255999] == 255);

    screen.assign(32000, 0);
    screen[0] = 0x80;
    screen[2] = 0x40;
    screen[4] = 0x80;
    const auto medium = eon::decode_atari_st_colour_frame(eon::AtariStColourMode::medium, screen, palette);
    assert(medium && medium->width == 640 && medium->height == 200);
    assert(medium->rgba[0] == 255 && medium->rgba[1] == 0);
    assert(medium->rgba[4] == 0 && medium->rgba[5] == 255);
    assert(medium->rgba[16 * 4] == 255);
    assert(!eon::decode_atari_st_colour_frame(static_cast<eon::AtariStColourMode>(42), screen, palette));
    screen.pop_back();
    assert(!eon::decode_atari_st_colour_frame(eon::AtariStColourMode::low, screen, palette));
}
