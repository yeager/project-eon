#pragma once

#include "engine/deuteros_atari_state0_pass43.hpp"

namespace eon {

// $152b8 enters the script at +$3b4. $153a6 dispatches $0b,
// $08, $01 and $03. $1744a rebuilds the intermediate descriptors;
// $14cfc selects the ordinary sprite at index 2 for this frame.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_pass44(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video,
    const std::span<std::uint8_t> slots, const std::span<std::uint8_t> sprites,
    const std::span<const std::uint8_t> previous_screen,
    const std::span<std::uint8_t> screen,
    const std::span<const std::uint8_t> scratch, const DeuterosAtariSpriteCache& cache) {
    if (!payload.generation || video.generation != payload.generation
        || !video.setscreen_applied || video.waiting_vsync
        || video.logical_screen != 0xb000 || video.physical_screen != 0xb000
        || slots.size() != 4 * 0x18 || sprites.size() != 0x3e6
        || previous_screen.size() != 32000 || screen.size() != 32000
        || scratch.size() != 0x3020 || cache.key != 0x8000
        || cache.width != 28 || cache.height != 0x804d || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800
        || setup->sprite_address != 0x273a2 + 0xbd6
        || setup->next_address != 0x273a2 + 0x29d8
        || setup->last_address != 0x273a2 + 0x2c58) return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto longword = [&](std::size_t i) -> std::uint32_t {
        return (static_cast<std::uint32_t>(word(i)) << 16U) | word(i + 2);
    };
    const auto sw = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(slots[i]) << 8U) | slots[i + 1];
    };
    const auto sl = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(sw(i)) << 16U) | sw(i + 2);
    };
    if (sw(0) != 1 || sw(2) != 8 || sw(4) != 103 || sw(6) != 3 || sw(8) != 0
        || sl(0x10) != 0x273a2 + 0x3b4
        || sw(0x18) != 0x8000 || sw(0x1a) != 7 || sw(0x1c) != 121
        || sw(0x1e) != 3 || sw(0x20) != 24 || sl(0x28) != 0x273a2 + 0x6e
        || word(0x3b4) != 11 || word(0x3b6) != 2 || word(0x3b8) != 1
        || word(0x3ba) != 8 || word(0x3bc) != 0xffff
        || word(0x3be) != 1 || word(0x3c0) != 2
        || word(0x3c2) != 3 || word(0x3c4) != 2) return std::nullopt;
    for (std::size_t n = 2; n < 4; ++n) {
        const auto i = n * 0x18;
        if (sw(i) != 0xff || sw(i + 6) != 3 || sw(i + 8) != 38) return std::nullopt;
    }
    // Validate the previous visible rectangles before reusing them.
    std::array<std::uint8_t, 17 * 24> first{};
    std::array<std::uint8_t, 77 * 56> packed{};
    for (std::size_t r = 0; r < 17; ++r)
        std::copy_n(previous_screen.begin() + static_cast<std::ptrdiff_t>((103 + r) * 160 + 64),
            24, first.begin() + static_cast<std::ptrdiff_t>(r * 24));
    for (std::size_t r = 0; r < 77; ++r)
        std::copy_n(scratch.begin() + static_cast<std::ptrdiff_t>(r * 160),
            56, packed.begin() + static_cast<std::ptrdiff_t>(r * 56));
    if (to_hex(sha256(first)) != "3243ec4a1a17d3a9cec06a222b7682e2d77a99ed6b20ac9d01d2379023dcf255"
        || to_hex(sha256(packed)) != "091021fb6c45ee46c22f083f8a3c166b70f1f3f86e9996e9b74687d849f232db")
        return std::nullopt;
    // $1744a copies even descriptor offsets; odd offsets leave the
    // corresponding pointer unchanged. Stage all writes before commit.
    std::array<std::uint8_t, 0x3e6> next_sprites{};
    std::copy(sprites.begin(), sprites.end(), next_sprites.begin());
    const auto put = [](auto& dest, std::size_t i, unsigned v) {
        dest[i] = static_cast<std::uint8_t>(v >> 8U);
        dest[i + 1] = static_cast<std::uint8_t>(v);
    };
    const auto ptr = [&](auto& dest, std::size_t i, std::uint32_t v) {
        put(dest, i, v >> 16U); put(dest, i + 2, v);
    };
    constexpr std::size_t descriptor = 0xbd6 + 2 * 0x1c;
    if (word(descriptor) != 0 || word(descriptor + 2) != 0xf8) return std::nullopt;
    // $17492 loads the descriptor's second word into D7;
    // $174de stores it at $16ee4 on return.
    put(next_sprites, 0, word(descriptor + 2)); ptr(next_sprites, 0x16f06 - 0x16ee4, 0);
    for (unsigned n = 0; n < 6; ++n) {
        const auto offset = longword(descriptor + 4 + n * 4);
        if (offset & 1U) continue;
        const auto source = static_cast<std::size_t>(0xbd6 + offset);
        if (!offset || source > payload.requested_bytes - 2) return std::nullopt;
        const auto count = static_cast<unsigned>(static_cast<std::uint16_t>(word(source) << 3U)) + 1;
        const auto dest = 0x16f0aU + n * 0xa0U;
        if (count > 80 || count * 2 > payload.requested_bytes - source - 2
            || dest - 0x16ee4U + count * 2 > next_sprites.size()) return std::nullopt;
        ptr(next_sprites, 0x16eee - 0x16ee4 + n * 4, dest);
        for (unsigned i = 0; i < count; ++i)
            put(next_sprites, dest - 0x16ee4 + i * 2, word(source + 2 + i * 2));
    }
    // $14cfc selects sprite 2. The independent X word remains 8.
    const auto source = static_cast<std::size_t>(0x2c58 + longword(0x29d8 + 8));
    if (source > payload.requested_bytes - 4 || word(source) != 12 || word(source + 2) != 18)
        return std::nullopt;
    std::array<std::uint8_t, 32000> raster{};
    std::size_t cursor = source + 4, emitted = 0;
    constexpr std::size_t total = 12 * 18;
    const auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
        const auto at = (102 + emitted / 12) * 160 + 8 * 8 + (emitted % 12) * 2;
        raster[at] = hi; raster[at + 1] = lo; ++emitted;
    };
    while (emitted < total) {
        if (cursor >= payload.requested_bytes) return std::nullopt;
        const auto tag = bytes[cursor++];
        std::size_t count = tag & 0x3fU;
        if (!count && tag < 0x80) return std::nullopt;
        if (tag < 0x40) {
            for (std::size_t i = 0; i < count && emitted < total; ++i) {
                if (cursor + 2 > payload.requested_bytes) return std::nullopt;
                const auto hi = bytes[cursor++], lo = bytes[cursor++]; emit(hi, lo);
            }
        } else if (tag < 0x80) {
            if (cursor >= payload.requested_bytes) return std::nullopt;
            const auto v = bytes[cursor++];
            for (std::size_t i = 0; i < count && emitted < total; ++i) emit(v, v);
        } else {
            if (tag < 0xc0) {
                if (cursor >= payload.requested_bytes) return std::nullopt;
                count = (count << 8U) | bytes[cursor++];
            }
            if (!count || cursor + 2 > payload.requested_bytes) return std::nullopt;
            const auto lo = bytes[cursor++], hi = bytes[cursor++];
            for (std::size_t i = 0; i < count && emitted < total; ++i) emit(hi, lo);
        }
    }
    for (std::size_t r = 0; r < 77; ++r)
        for (std::size_t g = 0; g < 7; ++g) {
            std::uint16_t mask = 0;
            std::array<std::uint16_t, 4> planes{};
            for (std::size_t p = 0; p < 4; ++p) {
                const auto at = r * 56 + g * 8 + p * 2;
                planes[p] = static_cast<std::uint16_t>((packed[at] << 8U) | packed[at + 1]);
                mask |= planes[p];
            }
            for (std::size_t p = 0; p < 4; ++p) {
                const auto at = (121 + r) * 160 + 56 + g * 8 + p * 2;
                const auto old = static_cast<std::uint16_t>((raster[at] << 8U) | raster[at + 1]);
                const auto v = static_cast<std::uint16_t>((old & ~mask) | planes[p]);
                raster[at] = static_cast<std::uint8_t>(v >> 8U);
                raster[at + 1] = static_cast<std::uint8_t>(v);
            }
        }
    put(slots, 0, 2); put(slots, 4, 102); put(slots, 6, 3); put(slots, 8, 1);
    ptr(slots, 0x10, 0x273a2 + 0x3c6);
    put(slots, 0x20, 23); put(slots, 2 * 0x18 + 8, 37); put(slots, 3 * 0x18 + 8, 37);
    std::copy(next_sprites.begin(), next_sprites.end(), sprites.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    return DeuterosAtariState0Tick{payload.generation, 44, 0x71100, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_pass44_setscreen(
    const DeuterosAtariState0Tick& tick, const bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !tick.generation || tick.generation != video.generation
        || tick.frame_counter != 44 || tick.stop_before_address != 0x155c4
        || tick.screen_address != 0x71100 || !video.setscreen_applied
        || video.waiting_vsync || video.sequence == UINT64_MAX) return std::nullopt;
    video.logical_screen = tick.screen_address;
    video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon
