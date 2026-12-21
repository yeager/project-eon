#pragma once

#include "engine/deuteros_atari_state0_fourth_tick.hpp"

namespace eon {

// The two type-6 objects move by -2 until the first timer expires.
// The caller owns both screen buffers, the cached four-plane sprite
// and the object slots. The next script is left pending at pass 42.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_movement(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video,
    const std::uint16_t counter_before, const std::uint32_t screen_25f0,
    const std::uint32_t screen_25f4, const std::uint32_t owned_screen_address,
    const std::span<std::uint8_t> slots,
    const std::span<const std::uint8_t> previous_screen,
    const std::span<std::uint8_t> screen,
    const std::span<const std::uint8_t> scratch, const DeuterosAtariSpriteCache& cache) {
    if (counter_before < 4 || counter_before > 41 || !payload.generation
        || video.generation != payload.generation || !video.setscreen_applied || video.waiting_vsync
        || video.physical_screen != ((counter_before & 1U) ? screen_25f0 : screen_25f4)
        || video.logical_screen != video.physical_screen
        || owned_screen_address != ((counter_before & 1U) ? screen_25f4 : screen_25f0)
        || owned_screen_address < 0x8000 || owned_screen_address > 0x80000U - 32000
        || (owned_screen_address & 0xffU) || slots.size() != 4 * 0x18
        || previous_screen.size() != 32000 || screen.size() != 32000 || scratch.size() != 0x3020
        || cache.key != 0x8000 || cache.width != 28 || cache.height != 0x804d
        || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800) return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto sw = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(slots[i]) << 8U) | slots[i + 1];
    };
    const auto sl = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(sw(i)) << 16U) | sw(i + 2);
    };
    const auto step = static_cast<unsigned>(counter_before - 4);
    const auto y0 = 181U - 2 * step;
    const auto y1 = 199U - 2 * step;
    if (sw(0) != 1 || sw(2) != 8 || sw(4) != y0 || sw(6) != 6
        || sw(8) != 42 - counter_before || sw(10) != 0xfffe || sl(12) != 0
        || sl(16) != 0x273a2U + 0x3b0
        || sw(0x18) != 0x8000 || sw(0x1a) != 7 || sw(0x1c) != y1
        || sw(0x1e) != (counter_before == 4 ? 3U : 6U)
        || sw(0x20) != (counter_before == 4 ? 0U : 42U - counter_before)
        || sl(0x28) != 0x273a2U + (counter_before == 4 ? 0x60 : 0x6a)
        || word(0x60) != 6 || word(0x62) != 0x26 || word(0x64) != 0xfffe
        || word(0x66) || word(0x68)) return std::nullopt;
    for (std::size_t n = 2; n < 4; ++n) {
        const auto i = n * 0x18;
        if (sw(i) != 0xff || sw(i + 6) != 3 || sw(i + 8) != 81U - counter_before)
            return std::nullopt;
    }
    // Validate the source-projected sprite rectangles independently
    // of their current positions and of unused scratch bytes.
    std::array<std::uint8_t, 17 * 24> first{};
    std::array<std::uint8_t, 77 * 56> packed{};
    for (std::size_t r = 0; r < 17; ++r)
        std::copy_n(previous_screen.begin() + static_cast<std::ptrdiff_t>((y0 + r) * 160 + 64),
            24, first.begin() + static_cast<std::ptrdiff_t>(r * 24));
    for (std::size_t r = 0; r < 77; ++r)
        std::copy_n(scratch.begin() + static_cast<std::ptrdiff_t>(r * 160),
            56, packed.begin() + static_cast<std::ptrdiff_t>(r * 56));
    if (to_hex(sha256(first)) != "3243ec4a1a17d3a9cec06a222b7682e2d77a99ed6b20ac9d01d2379023dcf255"
        || to_hex(sha256(packed)) != "091021fb6c45ee46c22f083f8a3c166b70f1f3f86e9996e9b74687d849f232db")
        return std::nullopt;
    std::array<std::uint8_t, 32000> raster{};
    for (std::size_t r = 0; r < 17; ++r)
        std::copy_n(first.begin() + static_cast<std::ptrdiff_t>(r * 24), 24,
            raster.begin() + static_cast<std::ptrdiff_t>((y0 - 2 + r) * 160 + 64));
    const auto next_y1 = y1 - 2;
    for (std::size_t r = 0; r < 77 && next_y1 + r < 200; ++r)
        for (std::size_t g = 0; g < 7; ++g) {
            std::uint16_t mask = 0;
            std::array<std::uint16_t, 4> planes{};
            for (std::size_t p = 0; p < 4; ++p) {
                const auto at = r * 56 + g * 8 + p * 2;
                planes[p] = static_cast<std::uint16_t>((packed[at] << 8U) | packed[at + 1]);
                mask |= planes[p];
            }
            for (std::size_t p = 0; p < 4; ++p) {
                const auto at = (next_y1 + r) * 160 + 56 + g * 8 + p * 2;
                const auto old = static_cast<std::uint16_t>((raster[at] << 8U) | raster[at + 1]);
                const auto value = static_cast<std::uint16_t>((old & ~mask) | planes[p]);
                raster[at] = static_cast<std::uint8_t>(value >> 8U);
                raster[at + 1] = static_cast<std::uint8_t>(value);
            }
        }
    const auto put = [&](std::size_t i, unsigned value) {
        slots[i] = static_cast<std::uint8_t>(value >> 8U);
        slots[i + 1] = static_cast<std::uint8_t>(value);
    };
    put(4, y0 - 2); put(8, 41 - counter_before);
    put(0x1c, next_y1); put(0x20, 41 - counter_before);
    if (counter_before == 4) {
        put(0x1e, 6);
        put(0x22, 0xfffe);
        put(0x24, 0); put(0x26, 0);
        slots[0x28] = 0; slots[0x29] = 2; slots[0x2a] = 0x74; slots[0x2b] = 0x0c;
        // $273a2 + $6a = $2740c.
    }
    put(2 * 0x18 + 8, 80 - counter_before);
    put(3 * 0x18 + 8, 80 - counter_before);
    std::copy(raster.begin(), raster.end(), screen.begin());
    return DeuterosAtariState0Tick{payload.generation,
        static_cast<std::uint16_t>(counter_before + 1), owned_screen_address, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_movement_setscreen(
    const DeuterosAtariState0Tick& tick, const bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !tick.generation || tick.generation != video.generation
        || tick.frame_counter < 5 || tick.frame_counter > 42 || tick.stop_before_address != 0x155c4
        || !video.setscreen_applied || video.waiting_vsync || video.sequence == UINT64_MAX
        || tick.screen_address < 0x8000 || tick.screen_address > 0x80000U - 32000
        || (tick.screen_address & 0xffU)) return std::nullopt;
    video.logical_screen = tick.screen_address;
    video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon
