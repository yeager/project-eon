#pragma once
#include "engine/deuteros_atari_state2_initial.hpp"

namespace eon {
struct AtariState2SecondFrame {
    std::array<std::uint8_t, 120> slots;
    std::array<std::uint8_t, 32000> screen;
    std::array<std::uint16_t, 16> palette;
    std::uint32_t palette_address, stop_before_address;
    std::uint8_t display_flag;
};
// Bounded projection of the first $1528c after the initial $155c4 VBL.
[[nodiscard]] inline std::optional<AtariState2SecondFrame> project_atari_state2_second_frame(
    const AtariState2DiskLoad& load, const AtariState2FirstFrame& first) {
    const auto verified = project_atari_state2_first_frame(load);
    if (!verified || first.generation != verified->generation || first.slots != verified->slots
        || first.palette != verified->palette || first.screen != verified->screen
        || first.palette_address != verified->palette_address || first.sound_address != verified->sound_address
        || first.sound_number != verified->sound_number || first.stop_before_address != verified->stop_before_address
        || first.required_services != verified->required_services) return std::nullopt;
    AtariState2SecondFrame out{first.slots, {}, first.palette, first.palette_address, 0x155c4, 0};
    const auto b = std::span(load.payload);
    const auto w = [&](std::size_t p) -> std::uint16_t {
        return static_cast<std::uint16_t>((b[p] << 8U) | b[p+1]);
    };
    const auto l = [&](std::size_t p) -> std::uint32_t {
        return (static_cast<std::uint32_t>(w(p)) << 16U) | w(p+2);
    };
    const auto sw = [&](std::size_t p) -> std::uint16_t {
        return static_cast<std::uint16_t>((out.slots[p] << 8U) | out.slots[p+1]);
    };
    const auto put = [&](std::size_t p, std::uint16_t v) {
        out.slots[p] = static_cast<std::uint8_t>(v >> 8U);
        out.slots[p+1] = static_cast<std::uint8_t>(v);
    };
    const auto ptr = [&](std::size_t p, std::uint32_t v) {
        put(p, static_cast<std::uint16_t>(v >> 16U)); put(p+2, static_cast<std::uint16_t>(v));
    };
    for (std::size_t s = 0; s < out.slots.size(); s += 24) {
        unsigned budget = 32;
        while (true) {
            if (!budget--) return std::nullopt;
            const auto pointer = (static_cast<std::uint32_t>(sw(s+16)) << 16U) | sw(s+18);
            if (!pointer) break;
            const auto type = sw(s+6);
            if (type == 3 && sw(s+8)) { put(s+8, sw(s+8)-1); break; }
            if (type == 5) {
                const auto target = sw(s+10);
                if (target >= 1 || 1-target > 12) break; // source $15692 after first VBL
            } else if (type != 3) return std::nullopt;
            if (pointer < 0x273a2 || (pointer & 1) || pointer-0x273a2 > load.requested_bytes-2)
                return std::nullopt;
            std::size_t p = pointer-0x273a2;
            const auto take = [&](std::uint16_t& v) {
                if (p > load.requested_bytes-2) return false;
                v = w(p); p += 2; return true;
            };
            bool done = false;
            while (!done) {
                if (!budget--) return std::nullopt;
                std::uint16_t op, a, c;
                if (!take(op)) return std::nullopt;
                switch (op) {
                case 1: if (!take(a)) return std::nullopt; put(s, a); break;
                case 2: if (!take(a) || !take(c)) return std::nullopt; put(s+2,a); put(s+4,c); break;
                case 3: if (!take(a)) return std::nullopt; put(s+6,3); put(s+8,a); done = true; break;
                case 4:
                    if (!take(a) || a > 1) return std::nullopt;
                    out.palette_address = 0x273a2 + 0xa8c + a*32;
                    for (unsigned i=0; i<16; ++i) out.palette[i] = w(0xa8c+a*32+i*2);
                    break;
                case 5: if (!take(a) || !take(c)) return std::nullopt;
                    put(s+6,5); put(s+8,a); put(s+10,c); done = true; break;
                case 14: if (!take(a) || a > 255) return std::nullopt;
                    out.display_flag = static_cast<std::uint8_t>(a); break;
                default: return std::nullopt;
                }
            }
            ptr(s+16, 0x273a2 + static_cast<std::uint32_t>(p));
        }
    }
    for (std::size_t s=0; s<out.slots.size(); s+=24) {
        const auto key=sw(s), x=sw(s+2), y=sw(s+4);
        if (!sw(s+6) || key == 255) continue;
        if (key > 1 || x >= 20 || y >= 200) return std::nullopt;
        const std::size_t source = 0x1872 + l(0x1772 + key*4);
        if (source > load.requested_bytes-4) return std::nullopt;
        const unsigned width=w(source), height=w(source+2);
        if (!width || width > 80 || !height || height > 200 || x*8+width*2 > 160)
            return std::nullopt;
        const unsigned rows=std::min(height, 200U-y);
        const std::size_t total=static_cast<std::size_t>(width)*rows;
        std::size_t p=source+4, emitted=0;
        const auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
            const auto at=(y+emitted/width)*160 + x*8 + (emitted%width)*2;
            out.screen[at]=hi; out.screen[at+1]=lo; ++emitted;
        };
        while (emitted < total) {
            if (p >= load.requested_bytes) return std::nullopt;
            const auto tag=b[p++]; std::size_t count=tag&63U;
            if (!count && tag < 128) return std::nullopt;
            if (tag < 64) {
                for (std::size_t n=0; n<count && emitted<total; ++n) {
                    if (p+2 > load.requested_bytes) return std::nullopt;
                    const auto hi=b[p++], lo=b[p++]; emit(hi,lo);
                }
            } else if (tag < 128) {
                if (p >= load.requested_bytes) return std::nullopt;
                const auto v=b[p++];
                for (std::size_t n=0; n<count && emitted<total; ++n) emit(v,v);
            } else {
                if (tag < 192) {
                    if (p >= load.requested_bytes) return std::nullopt;
                    count=(count<<8U)|b[p++];
                }
                if (!count) count=65536;
                if (p+2 > load.requested_bytes) return std::nullopt;
                const auto lo=b[p++], hi=b[p++];
                for (std::size_t n=0; n<count && emitted<total; ++n) emit(hi,lo);
            }
        }
    }
    return out;
}
} // namespace eon
