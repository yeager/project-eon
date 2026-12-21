#pragma once

#include "engine/deuteros_atari_state0_fourth_tick_boundary.hpp"

namespace eon {

struct DeuterosAtariSpriteCache {
    std::uint16_t key = 0xffff;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
};

// Complete the first special $8000 draw. $14c34 decodes sprite zero
// to the virtual $1f6a2 scratch buffer, then $14f08 composites its
// four planes. Only the single visible bottom row is admitted here.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_fourth_tick(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video,
    const std::uint32_t screen_25f0, const std::uint32_t screen_25f4,
    const std::uint32_t owned_screen_address, const std::span<std::uint8_t> slots,
    const std::span<const std::uint8_t> previous_screen,
    const std::span<std::uint8_t> screen, const std::span<std::uint8_t> scratch,
    DeuterosAtariSpriteCache& cache) {
    if (scratch.size() != 0x3020 || cache.key != 0xffff || screen.size() != 32000
        || slots.size() != 4 * 0x18) return std::nullopt;
    std::array<std::uint8_t, 4 * 0x18> next_slots{};
    std::array<std::uint8_t, 32000> raster{};
    std::array<std::uint8_t, 0x3020> next_scratch{};
    std::copy(slots.begin(), slots.end(), next_slots.begin());
    std::copy(scratch.begin(), scratch.end(), next_scratch.begin());
    const auto boundary = advance_deuteros_atari_state0_fourth_tick_boundary(
        loaded, payload, video, 3, screen_25f0, screen_25f4, owned_screen_address,
        next_slots, previous_screen, raster);
    if (!boundary) return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || setup->last_address != 0x273a2U + 0x2c58
        || setup->next_address != 0x273a2U + 0x29d8
        || word(0x2c58) != 28 || word(0x2c5a) != 0x804d
        || to_hex(sha256(loaded.subspan(0x1a34, 0xa4))) !=
            "a133e0357d3bbaa7b8bf4f20463d2c9f1a2ca72499bf88a6b61f4120819ba665"
        || to_hex(sha256(loaded.subspan(0x1c0a, 0xfc))) !=
            "f8982099d2b28ee2db9a30dbe9e606e3ffa36be114e6392151bb77c7c16695f1"
        || to_hex(sha256(loaded.subspan(0x1d08, 0x80))) !=
            "8506899aa2e19ff9fa9b7f02a46bd7b8384910985dc4199669bcee2531835e9a")
        return std::nullopt;
    std::size_t cursor = 0x2c5c, emitted = 0;
    constexpr std::size_t plane_words = 7 * 77, total_words = plane_words * 4;
    const auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
        const auto plane = emitted / plane_words;
        const auto within = emitted % plane_words;
        const auto at = (within / 7) * 160 + (within % 7) * 8 + plane * 2;
        next_scratch[at] = hi; next_scratch[at + 1] = lo;
        ++emitted;
    };
    while (emitted < total_words) {
        if (cursor >= payload.requested_bytes) return std::nullopt;
        const auto tag = bytes[cursor++];
        std::size_t count = tag & 0x3fU;
        if (tag < 0x40) {
            if (!count) count = 256;
            for (std::size_t i = 0; i < count && emitted < total_words; ++i) {
                if (cursor + 2 > payload.requested_bytes) return std::nullopt;
                const auto hi = bytes[cursor++], lo = bytes[cursor++];
                emit(hi, lo);
            }
        } else if (tag < 0x80) {
            if (!count) count = 65536;
            if (cursor >= payload.requested_bytes) return std::nullopt;
            const auto value = bytes[cursor++];
            for (std::size_t i = 0; i < count && emitted < total_words; ++i) emit(value, value);
        } else {
            if (tag < 0xc0) {
                if (cursor >= payload.requested_bytes) return std::nullopt;
                count = (count << 8U) | bytes[cursor++];
            }
            if (!count) count = 65536;
            if (cursor + 2 > payload.requested_bytes) return std::nullopt;
            const auto lo = bytes[cursor++], hi = bytes[cursor++];
            for (std::size_t i = 0; i < count && emitted < total_words; ++i) emit(hi, lo);
        }
    }
    // At Y=199 only one of the 77 rows survives clipping. The
    // source's mask preserves destination bits outside the sprite.
    constexpr std::size_t dest = 199 * 160 + 7 * 8;
    for (std::size_t group = 0; group < 7; ++group) {
        std::uint16_t mask = 0;
        std::array<std::uint16_t, 4> planes{};
        for (std::size_t plane = 0; plane < 4; ++plane) {
            const auto at = group * 8 + plane * 2;
            planes[plane] = static_cast<std::uint16_t>((next_scratch[at] << 8U) | next_scratch[at + 1]);
            mask |= planes[plane];
        }
        for (std::size_t plane = 0; plane < 4; ++plane) {
            const auto at = dest + group * 8 + plane * 2;
            const auto old = static_cast<std::uint16_t>((raster[at] << 8U) | raster[at + 1]);
            const auto value = static_cast<std::uint16_t>((old & ~mask) | planes[plane]);
            raster[at] = static_cast<std::uint8_t>(value >> 8U);
            raster[at + 1] = static_cast<std::uint8_t>(value);
        }
    }
    std::copy(next_slots.begin(), next_slots.end(), slots.begin());
    std::copy(next_scratch.begin(), next_scratch.end(), scratch.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    cache = {0x8000, 28, 0x804d};
    return DeuterosAtariState0Tick{payload.generation, 4, owned_screen_address, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_fourth_setscreen(
    const DeuterosAtariState0Tick& tick, const bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !tick.generation || tick.generation != video.generation
        || tick.frame_counter != 4 || tick.stop_before_address != 0x155c4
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
