#include "engine/deuteros_amiga_sprite_control.hpp"
#include "engine/deuteros_amiga_sprite_pixels.hpp"
#include "engine/deuteros_amiga_title_special_hit.hpp"

#include <iostream>

using eon::deuteros_amiga_sprite_control;
using eon::deuteros_amiga_title_special_hit;
constexpr auto title_viewport = eon::deuteros_amiga_eon_title_sprite_viewport();
static_assert([] {
    std::array<std::uint16_t, 20> rgb4{};
    rgb4[17] = 0xabc;
    rgb4[18] = 0x123;
    rgb4[19] = 0xf00;
    const auto palette = eon::deuteros_amiga_eon_sprite_palette(rgb4);
    return palette[0][3] == 0 && palette[1] == std::array<std::uint8_t, 4>{170, 187, 204, 255}
        && palette[2] == std::array<std::uint8_t, 4>{17, 34, 51, 255}
        && palette[3] == std::array<std::uint8_t, 4>{255, 0, 0, 255};
}());
static_assert(title_viewport.viewport_address == 0x12e12);
static_assert(deuteros_amiga_sprite_control({10, 10, 12,
    title_viewport.display_x_offset, title_viewport.display_y_offset,
    title_viewport.viewport_y_offset, title_viewport.viewport_mode, 0}) == 0x15052100U);
static_assert(deuteros_amiga_title_special_hit(127, 186, 0).next_pc == 0x225ce);
static_assert(deuteros_amiga_title_special_hit(128, 185, 0).next_pc == 0x225ce);
static_assert(deuteros_amiga_title_special_hit(128, 186, 0).next_pc == 0x22484);
static_assert(deuteros_amiga_title_special_hit(317, 197, 0).selector_index == 0x6c);
static_assert(deuteros_amiga_title_special_hit(317, 197, 0).selector_identity == 0x1a);
static_assert(deuteros_amiga_title_special_hit(317, 197, 0x1a).next_pc == 0x225c2);
static_assert(deuteros_amiga_title_special_hit(318, 197, 0).next_pc == 0x225ce);
static_assert(deuteros_amiga_title_special_hit(317, 198, 0).next_pc == 0x225ce);

static_assert([] {
    std::array<std::uint8_t, 52> image{};
    image[4] = 0x80;
    image[6] = 0x40;
    const auto rows = eon::decode_deuteros_amiga_sprite_rows(image);
    return rows && (*rows)[0] == 0x60000000U && (*rows)[1] == 0
        && eon::deuteros_amiga_sprite_pixel((*rows)[0], 0) == 1
        && eon::deuteros_amiga_sprite_pixel((*rows)[0], 1) == 2
        && eon::deuteros_amiga_sprite_pixel((*rows)[0], 15) == 0
        && eon::deuteros_amiga_sprite_pixel((*rows)[0], 16) == 0
        && !eon::decode_deuteros_amiga_sprite_rows(std::span(image).first(51));
}());

// Position, minimum vertical start, and preserved control bits.
static_assert(deuteros_amiga_sprite_control({10, 10, 12, 0, 0, 0, 0, 0x80})
    == 0x15052180U);
// High resolution and double scan each halve their coordinate first.
static_assert(deuteros_amiga_sprite_control({11, 21, 12, 1, 2, 3, 0x8004, 0x80})
    == 0x15032180U);
// The ninth coordinate bits and horizontal low bit are packed into control.
static_assert(deuteros_amiga_sprite_control({0x123, 0x120, 0x90, 0, 0, 0, 0, 0xf8})
    == 0x2091b0ffU);

// The optional stdin interface lets the offline ROM verifier compare the
// compiled calculation with the hash-bound instruction span.
int main() {
    eon::DeuterosAmigaSpriteControlInput input{};
    while (std::cin >> std::hex >> input.x >> input.y >> input.height
        >> input.display_x_offset >> input.display_y_offset >> input.viewport_y_offset
        >> input.viewport_mode >> input.previous_control) {
        std::cout << std::hex << deuteros_amiga_sprite_control(input) << '\n';
    }
    return std::cin.eof() ? 0 : 1;
}
