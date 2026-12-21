#pragma once

#include "engine/deuteros_atari_state0_general_renderer.hpp"

namespace eon {
struct AtariPostWaitSavedBackground {
    std::array<std::uint8_t, 32000> pixels{};
    unsigned y = 0, height = 0;
};

// Project the $15344 slot draw loop and the observed $14cfc/$14c34
// sprite paths. Only owned buffers are changed, and unsupported shapes or
// offsets reject the complete frame.
[[nodiscard]] inline bool render_atari_post_wait_general(
    const DeuterosAtariState0InitialPayload& payload,
    const std::span<std::uint8_t> slots,
    const std::span<std::uint8_t> scratch, DeuterosAtariSpriteCache& cache,
    AtariPostWaitSavedBackground& saved,
    const std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x3de00 || setup->next_address != 0x273a2 + 0x22b2
        || setup->last_address != 0x273a2 + 0x24b2 || slots.size() != 6 * 0x18
        || (scratch.size() != 0x3020 && scratch.size() != 32000) || screen.size() != 32000) return false;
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
    std::array<std::uint8_t, 32000> raster{};
    auto next_saved = saved;
    std::array<std::uint8_t, 32000> next_scratch{};
    std::copy(scratch.begin(), scratch.end(), next_scratch.begin());
    auto next_cache = cache;
    for (std::size_t slot = 0; slot < slots.size(); slot += 0x18) {
        const auto key = sw(slot);
        if (key == 0xffff && slot == 0) {
            // $14fdc restores to the slot's current Y, which may have
            // changed since the background was saved.
            const auto destination_y = sw(slot + 4);
            if (!next_saved.height || next_saved.y >= 200 || destination_y >= 200) return false;
            const auto count = std::min({next_saved.height, 200U - next_saved.y, 200U - destination_y}) * 160U;
            std::copy_n(next_saved.pixels.begin() + next_saved.y * 160U, count,
                        raster.begin() + destination_y * 160U);
            continue;
        }
        if ((key & 0x4000U) && (key & 0x8000U) && (slot != 0 || key != 0xc000)) return false;
        if (!sw(slot + 6) || key == 0xff) continue;
        const auto x = sw(slot + 2);
        const auto y = static_cast<std::int16_t>(sw(slot + 4));
        const bool special = (key & 0x8000U) != 0;
        if ((special && (key & 0x3f00U)) || (!special && key > 127)
            || (key & 0xffU) > 127 || x >= 20 || y >= 200 || y < -199 || (!special && y < 0)) return false;
        const auto source = static_cast<std::size_t>(0x24b2 + longword(0x22b2 + (key & 0xffU) * 4));
        if (source > payload.requested_bytes - 4) return false;
        const auto width = word(source), height_word = word(source + 2);
        const auto height = height_word & 0xffU;
        const bool planar = (height_word & 0x8000U) != 0;
        if (!width || !height || width > 80 || height > 200
            || (planar && (width % 4 || height_word != (0x8000U | height)))
            || (!special && !planar && height_word != height)
            || (special && (width % 4 || static_cast<std::size_t>(height) * 160 > scratch.size()
                || (!planar && height_word != height)))
            || (key == 0x8000 && (width != 28 || height_word != 0x804d))) return false;
        if (key == 0x8000 && next_cache.key == key) {
            if (next_cache.width != width || next_cache.height != height_word) return false;
        } else {
            std::size_t cursor = source + 4, emitted = 0;
            const auto visible_height = special ? height : std::min(height, static_cast<unsigned>(200 - y));
            const auto total = static_cast<std::size_t>(width) * visible_height;
            const auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
                if (special && planar) {
                    const auto plane_words = static_cast<std::size_t>(width / 4) * visible_height;
                    const auto plane = emitted / plane_words, within = emitted % plane_words;
                    const auto at = (within / (width / 4)) * 160 + (within % (width / 4)) * 8 + plane * 2;
                    next_scratch[at] = hi; next_scratch[at + 1] = lo;
                } else if (special) {
                    const auto at = (emitted / width) * 160 + (emitted % width) * 2;
                    next_scratch[at] = hi; next_scratch[at + 1] = lo;
                } else if (planar) {
                    const auto plane_words = static_cast<std::size_t>(width / 4) * visible_height;
                    const auto plane = emitted / plane_words, within = emitted % plane_words;
                    const auto at = (y + within / (width / 4)) * 160 + x * 8
                        + (within % (width / 4)) * 8 + plane * 2;
                    if (at + 1 < raster.size()) { raster[at] = hi; raster[at + 1] = lo; }
                } else {
                    const auto row = emitted / width, col = emitted % width;
                    const auto at = (y + row) * 160 + x * 8 + col * 2;
                    if (at + 1 < raster.size()) { raster[at] = hi; raster[at + 1] = lo; }
                }
                ++emitted;
            };
            while (emitted < total) {
                if (cursor >= payload.requested_bytes) return false;
                const auto tag = bytes[cursor++];
                std::size_t count = tag & 0x3fU;
                if (!count && !special && tag < 0x80) return false;
                if (tag < 0x40) {
                    if (!count) count = 256;
                    for (std::size_t n = 0; n < count && emitted < total; ++n) {
                        if (cursor + 2 > payload.requested_bytes) return false;
                        const auto hi = bytes[cursor++], lo = bytes[cursor++]; emit(hi, lo);
                    }
                } else if (tag < 0x80) {
                    if (!count) count = 65536;
                    if (cursor >= payload.requested_bytes) return false;
                    const auto v = bytes[cursor++];
                    for (std::size_t n = 0; n < count && emitted < total; ++n) emit(v, v);
                } else {
                    if (tag < 0xc0) {
                        if (cursor >= payload.requested_bytes) return false;
                        count = (count << 8U) | bytes[cursor++];
                    }
                    if (!count) count = 65536;
                    if (cursor + 2 > payload.requested_bytes) return false;
                    const auto lo = bytes[cursor++], hi = bytes[cursor++];
                    for (std::size_t n = 0; n < count && emitted < total; ++n) emit(hi, lo);
                }
            }
            if (special) next_cache = {static_cast<std::uint16_t>(key), static_cast<std::uint16_t>(width),
                static_cast<std::uint16_t>(height_word)};
        }
        if (special) {
            if (key == 0x8000) {
            std::array<std::uint8_t, 77 * 56> packed{};
            for (std::size_t row = 0; row < 77; ++row)
                std::copy_n(next_scratch.begin() + static_cast<std::ptrdiff_t>(row * 160), 56,
                    packed.begin() + static_cast<std::ptrdiff_t>(row * 56));
            if (to_hex(sha256(packed)) != "091021fb6c45ee46c22f083f8a3c166b70f1f3f86e9996e9b74687d849f232db")
                return false;
            }
            for (std::size_t row = 0; row < height; ++row)
                if (const auto dest_y = static_cast<int>(row) + y; dest_y >= 0 && dest_y < 200)
                for (std::size_t group = 0; group < width / 4; ++group) {
                    std::uint16_t mask = 0;
                    std::array<std::uint16_t, 4> planes{};
                    for (std::size_t p = 0; p < 4; ++p) {
                        const auto at = row * 160 + group * 8 + p * 2;
                        planes[p] = static_cast<std::uint16_t>((next_scratch[at] << 8U) | next_scratch[at + 1]);
                        mask |= planes[p];
                    }
                    for (std::size_t p = 0; p < 4; ++p) {
                        const auto at = static_cast<std::size_t>(dest_y) * 160 + x * 8 + group * 8 + p * 2;
                        if (at + 1 >= raster.size()) continue;
                        const auto old = static_cast<std::uint16_t>((raster[at] << 8U) | raster[at + 1]);
                        const auto value = static_cast<std::uint16_t>((old & ~mask) | planes[p]);
                        raster[at] = static_cast<std::uint8_t>(value >> 8U);
                        raster[at + 1] = static_cast<std::uint8_t>(value);
                    }
                }
        }
        if (slot == 0 && key == 0xc000) {
            if (y < 0 || y >= 200) return false;
            next_saved.y = static_cast<unsigned>(y);
            next_saved.height = height;
            next_saved.pixels = raster;
        }
    }
    std::copy_n(next_scratch.begin(), scratch.size(), scratch.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    // $14f8a marks the one-shot source sprite after saving its background.
    // The admitted path places it in slot 0, before the other sprites.
    if (sw(0) == 0xc000) slots[0] = slots[1] = 0xff;
    saved = next_saved;
    cache = next_cache;
    return true;
}

} // namespace eon
