#pragma once

#include <cstdint>

namespace eon {

// Inputs to the position calculation in Kickstart 1.3 MoveSprite. The
// display offsets and viewport fields must come from an owned graphics
// context. This calculation alone does not establish that context.
struct DeuterosAmigaSpriteControlInput {
    std::uint16_t x, y, height;
    std::uint16_t display_x_offset, display_y_offset;
    std::uint16_t viewport_y_offset, viewport_mode;
    std::uint16_t previous_control;
};

// Eon's virtual low-resolution, non-interlaced display. These origins are
// policy choices in virtual display coordinates. They do not describe the
// original graphics.library allocation or a hardware display window.
struct DeuterosAmigaEonSpriteViewport {
    std::uint32_t viewport_address = 0;
    std::uint16_t display_x_offset = 0;
    std::uint16_t display_y_offset = 0;
    std::uint16_t viewport_y_offset = 0;
    std::uint16_t viewport_mode = 0;
};

[[nodiscard]] constexpr DeuterosAmigaEonSpriteViewport
deuteros_amiga_eon_title_sprite_viewport() noexcept {
    return {0x12e12, 0, 0, 0, 0};
}

[[nodiscard]] constexpr std::uint32_t deuteros_amiga_sprite_control(
    const DeuterosAmigaSpriteControlInput in) noexcept {
    const auto half_signed = [](const std::uint16_t value) {
        return static_cast<std::uint16_t>(static_cast<std::int16_t>(value) >> 1);
    };
    const auto x = (in.viewport_mode & 0x8000U) ? half_signed(in.x) : in.x;
    const auto y = (in.viewport_mode & 0x0004U) ? half_signed(in.y) : in.y;
    const auto horizontal = static_cast<std::uint16_t>(in.display_x_offset + x);
    const auto requested_vertical = static_cast<std::uint16_t>(
        in.display_y_offset + y + in.viewport_y_offset);
    const auto vertical = requested_vertical < 0x15U
        ? std::uint16_t{0x15} : requested_vertical;
    const auto end = static_cast<std::uint16_t>(in.height + vertical);
    const auto position = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(vertical) << 8U) | ((horizontal >> 1U) & 0xffU));
    const auto control = static_cast<std::uint16_t>(
        ((end & 0xffU) << 8U) | (in.previous_control & 0xf8U)
        | ((vertical >> 6U) & 4U) | (horizontal & 1U) | ((end >> 7U) & 2U));
    return (static_cast<std::uint32_t>(position) << 16U) | control;
}

} // namespace eon
