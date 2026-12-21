#pragma once
#include "engine/deuteros_atari_post_wait_first_frame.hpp"

namespace eon {
struct AtariPostWaitVisibleTick {
    std::optional<std::uint32_t> palette_offset;
    bool first_visible;
};

// Bound to selection 1 and the first visible sprite at source clock $c1.
// The caller owns the source VBL clock and palette service. Later scripts
// require separate admission.
inline std::optional<AtariPostWaitVisibleTick> advance_atari_post_wait_visible(
    const DeuterosAtariState0InitialPayload& payload, unsigned clock,
    std::span<std::uint8_t> slots, std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x3de00 || setup->object_count != 6
        || setup->next_address != 0x273a2 + 0x22b2 || setup->last_address != 0x273a2 + 0x24b2
        || clock < 1 || clock > 0xc1 || slots.size() != 0x90 || screen.size() != 32000)
        return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    constexpr std::uint32_t base = 0x273a2;
    auto word = [&](std::size_t p) -> unsigned { return (bytes[p] << 8U) | bytes[p+1]; };
    auto sw = [](std::span<const std::uint8_t> s, std::size_t p) -> unsigned {
        return (s[p] << 8U) | s[p+1];
    };
    std::array<std::uint8_t, 0x90> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    auto put = [&](std::size_t p, unsigned v) {
        next[p] = static_cast<std::uint8_t>(v >> 8U); next[p+1] = static_cast<std::uint8_t>(v);
    };
    auto pointer = [&](std::size_t p, std::uint32_t v) {
        put(p, v >> 16U); put(p+2, v);
    };
    std::optional<std::uint32_t> palette;
    for (std::size_t slot = 0; slot < next.size(); slot += 0x18) {
        unsigned budget = 32;
        while (budget--) {
            const auto type = sw(next, slot+6);
            if (type == 3 && sw(next, slot+8)) {
                put(slot+8, sw(next, slot+8)-1); break;
            }
            if (type == 5) {
                const auto target = sw(next, slot+0x0a);
                if (target >= clock || clock-target > 12) break;
            } else if (type != 3) return std::nullopt;
            const auto ptr = (sw(next, slot+0x10) << 16U) | sw(next, slot+0x12);
            if (ptr < base || (ptr & 1U) || ptr-base >= payload.requested_bytes) return std::nullopt;
            std::size_t p = ptr-base;
            auto take = [&]() -> std::optional<unsigned> {
                if (p + 2 > payload.requested_bytes) return std::nullopt;
                const auto v = word(p); p += 2; return v;
            };
            bool timed = false;
            while (budget--) {
                const auto op = take(); if (!op) return std::nullopt;
                if (*op == 4) {
                    const auto n = take();
                    if (!n || *n != 0x10 || palette) return std::nullopt;
                    palette = 0x1f4c + *n * 32;
                    if (*palette + 32 > payload.requested_bytes) return std::nullopt;
                } else if (*op == 5) {
                    const auto a = take(), b = take();
                    if (!a || !b) return std::nullopt;
                    put(slot+6, 5); put(slot+8, *a); put(slot+0x0a, *b);
                    pointer(slot+0x10, base + static_cast<std::uint32_t>(p));
                    timed = true; break;
                } else if (*op == 3) {
                    const auto n = take(); if (!n) return std::nullopt;
                    put(slot+6, 3); put(slot+8, *n);
                    pointer(slot+0x10, base + static_cast<std::uint32_t>(p));
                    timed = true; break;
                } else if (*op == 2) {
                    const auto x = take(), y = take(); if (!x || !y) return std::nullopt;
                    put(slot+2, *x); put(slot+4, *y);
                } else if (*op == 1) {
                    const auto key = take(); if (!key) return std::nullopt;
                    put(slot, *key);
                } else return std::nullopt;
            }
            if (!timed) return std::nullopt;
        }
        if (!budget) return std::nullopt;
    }
    std::array<std::uint8_t, 32000> raster{};
    bool visible = false;
    for (std::size_t s = 0; s < next.size(); s += 0x18) {
        const auto key = sw(next, s);
        if (!sw(next, s+6) || key == 0xff) continue;
        // The first admitted visible sprite uses the plain word-RLE path.
        if (clock != 0xc1 || visible || key != 0x15 || sw(next, s+2) != 18 || sw(next, s+4) != 60)
            return std::nullopt;
        visible = true;
        const auto l = [&](std::size_t p) { return (static_cast<std::uint32_t>(word(p)) << 16U) | word(p+2); };
        const std::size_t source = 0x24b2 + l(0x22b2 + key*4);
        if (source != 0x8da8 || source + 4 > payload.requested_bytes
            || word(source) != 8 || word(source+2) != 19) return std::nullopt;
        std::size_t p = source+4, out = 0;
        auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
            const auto dest = (60 + out/8)*160 + 18*8 + (out%8)*2;
            raster[dest] = hi; raster[dest+1] = lo; ++out;
        };
        while (out < 8*19) {
            if (p >= payload.requested_bytes) return std::nullopt;
            const auto tag = bytes[p++]; std::size_t count = tag & 0x3fU;
            if (tag < 0x40) {
                if (!count) return std::nullopt;
                while (count-- && out < 8*19) {
                    if (p+2 > payload.requested_bytes) return std::nullopt;
                    const auto hi = bytes[p++], lo = bytes[p++]; emit(hi, lo);
                }
            } else if (tag < 0x80) {
                if (!count) count = 65536;
                if (p >= payload.requested_bytes) return std::nullopt;
                const auto v = bytes[p++];
                while (count-- && out < 8*19) emit(v, v);
            } else {
                if (tag < 0xc0) {
                    if (p >= payload.requested_bytes) return std::nullopt;
                    count = (count << 8U) | bytes[p++];
                }
                if (!count) count = 65536;
                if (p+2 > payload.requested_bytes) return std::nullopt;
                const auto lo = bytes[p++], hi = bytes[p++];
                while (count-- && out < 8*19) emit(hi, lo);
            }
        }
    }
    std::copy(next.begin(), next.end(), slots.begin());
    std::copy(raster.begin(), raster.end(), screen.begin());
    return AtariPostWaitVisibleTick{palette, visible};
}
}
