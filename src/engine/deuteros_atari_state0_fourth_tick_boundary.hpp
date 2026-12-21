#pragma once

#include "engine/deuteros_atari_state0_second_tick.hpp"

namespace eon {

struct DeuterosAtariFourthTickBoundary {
    std::uint64_t generation = 0;
    std::uint16_t frame_counter = 0;
    std::uint32_t screen_address = 0;
    std::uint32_t stop_before_address = 0;
    std::size_t next_slot = 0;
};

// Project the fourth pass up to the special $8000 object renderer.
// The first sprite is unchanged and moves up two scanlines. Its
// previous source-projected raster must match the pinned frame hash.
// The destination remains incomplete until slot 1 is drawn.
[[nodiscard]] inline std::optional<DeuterosAtariFourthTickBoundary>
advance_deuteros_atari_state0_fourth_tick_boundary(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video,
    const std::uint16_t counter_before, const std::uint32_t screen_25f0,
    const std::uint32_t screen_25f4, const std::uint32_t owned_screen_address,
    const std::span<std::uint8_t> slots,
    const std::span<const std::uint8_t> previous_screen,
    const std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800 || counter_before != 3
        || !video.setscreen_applied || video.waiting_vsync || video.generation != payload.generation
        || video.logical_screen != screen_25f0 || video.physical_screen != screen_25f0
        || owned_screen_address != screen_25f4 || owned_screen_address < 0x8000
        || owned_screen_address > 0x80000U - 32000 || (owned_screen_address & 0xffU)
        || slots.size() != 4 * 0x18 || previous_screen.size() != 32000 || screen.size() != 32000
        || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(previous_screen)) != "b52e7fd5bf4024d2ef964bf789c6c6624bee9d52ccc05a12bda1c993536648a9")
        return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto slot_word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(slots[i]) << 8U) | slots[i + 1];
    };
    const auto slot_long = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(slot_word(i)) << 16U) | slot_word(i + 2);
    };
    constexpr std::array<unsigned, 4> waits{0, 0, 0x4e, 0x4e};
    constexpr std::array<std::uint32_t, 4> pointers{0x3a6, 0x52, 0x940, 0xa8c};
    for (std::size_t n = 0; n < 4; ++n) {
        const auto i = n * 0x18;
        if (slot_word(i) != (n ? 0xffU : 1U) || slot_word(i + 6) != 3
            || slot_word(i + 8) != waits[n] || slot_long(i + 0x10) != 0x273a2U + pointers[n])
            return std::nullopt;
    }
    // $15424 initializes type 6, two longwords and the next
    // script pointer. $15302 applies the signed Y increment, then
    // $152be decrements the type-6 wait word in the same pass.
    if (slot_word(2) != 8 || slot_word(4) != 183
        || word(0x3a6) != 6 || word(0x3a8) != 0x27 || word(0x3aa) != 0xfffe
        || word(0x3ac) || word(0x3ae)
        || word(0x52) != 1 || word(0x54) != 0x8000 || word(0x56) != 2
        || word(0x58) != 7 || word(0x5a) != 199 || word(0x5c) != 3 || word(0x5e) != 1)
        return std::nullopt;
    std::array<std::uint8_t, 4 * 0x18> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    const auto put_word = [&](std::size_t i, unsigned value) {
        next[i] = static_cast<std::uint8_t>(value >> 8U);
        next[i + 1] = static_cast<std::uint8_t>(value);
    };
    const auto put_long = [&](std::size_t i, std::uint32_t value) {
        put_word(i, value >> 16U); put_word(i + 2, value);
    };
    put_word(4, 181);
    put_word(6, 6);
    put_long(8, 0x0026fffe);
    put_long(0x0c, 0);
    put_long(0x10, 0x273a2 + 0x3b0);
    put_word(0x18, 0x8000);
    put_word(0x18 + 2, 7);
    put_word(0x18 + 4, 199);
    put_word(0x18 + 8, 0);
    put_long(0x18 + 0x10, 0x273a2 + 0x60);
    put_word(2 * 0x18 + 8, 0x4d);
    put_word(3 * 0x18 + 8, 0x4d);
    // The first sprite's source and X coordinate are unchanged.
    // Copy its 24-byte rows to the new Y position.
    std::array<std::uint8_t, 32000> raster{};
    for (std::size_t row = 0; row < 17; ++row)
        std::copy_n(previous_screen.begin() + static_cast<std::ptrdiff_t>((183 + row) * 160 + 64),
            24, raster.begin() + static_cast<std::ptrdiff_t>((181 + row) * 160 + 64));
    std::copy(next.begin(), next.end(), slots.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    return DeuterosAtariFourthTickBoundary{payload.generation, 4, owned_screen_address, 0x14bfa, 1};
}

} // namespace eon
