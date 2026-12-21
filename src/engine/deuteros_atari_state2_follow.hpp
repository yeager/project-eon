#pragma once

// Bounded Disk 2 source-script and sprite projection. The caller delivers VBL
// and supplies the source $15692 low word. No input or PSG state is synthesized.
#include "engine/deuteros_atari_state2_second_frame.hpp"

namespace eon {
struct AtariState2FollowState {
    AtariState2SecondFrame frame;
    std::array<std::uint8_t, 32000> saved{};
    unsigned saved_height = 0;
};
// Input clock is the source low word of $15692 after the delivered VBL.
inline std::optional<AtariState2FollowState> advance_atari_state2_follow(
    const AtariState2DiskLoad& load, const AtariState2FollowState& old, std::uint16_t clock) {
    if (!load.generation || load.requested_bytes != 0x13b36 || load.payload.size() != 0x13c00
        || to_hex(sha256(load.payload)) != "be90cd1e7375eea9791b175250ee3130063d954028eb880f29306b2af9e8a65f")
        return std::nullopt;
    auto next = old;
    next.frame.screen.fill(0);
    auto& slots=next.frame.slots;
    const auto b=std::span(load.payload);
    const auto w=[&](std::size_t p) -> std::uint16_t {
        return static_cast<std::uint16_t>((b[p]<<8U)|b[p+1]);
    };
    const auto l=[&](std::size_t p) -> std::uint32_t {
        return (static_cast<std::uint32_t>(w(p))<<16U)|w(p+2);
    };
    const auto sw=[&](std::size_t p) -> std::uint16_t {
        return static_cast<std::uint16_t>((slots[p]<<8U)|slots[p+1]);
    };
    const auto put=[&](std::size_t p,std::uint16_t v) {
        slots[p]=static_cast<std::uint8_t>(v>>8U); slots[p+1]=static_cast<std::uint8_t>(v);
    };
    const auto ptr=[&](std::size_t p,std::uint32_t v) {
        put(p,static_cast<std::uint16_t>(v>>16U)); put(p+2,static_cast<std::uint16_t>(v));
    };
    for (std::size_t s=0; s<slots.size(); s+=24) {
        unsigned budget=64;
        while (true) {
            if (!budget--) return std::nullopt;
            const auto pointer=(static_cast<std::uint32_t>(sw(s+16))<<16U)|sw(s+18);
            if (!pointer) break;
            const auto type=sw(s+6);
            if (!type) { ptr(s+16,0); break; }
            if (type==3) {
                if (sw(s+8)) { put(s+8,sw(s+8)-1); break; }
            } else if (type==5) {
                const auto t=sw(s+10);
                if (t>=clock || static_cast<unsigned>(clock-t)>12) break;
            } else if (type==6) {
                const auto sub=sw(s+14);
                if (sub&255U) { put(s+14,sub-1); break; }
                put(s+14,sw(s+12)); put(s+4,sw(s+4)+sw(s+10));
                if (sw(s+8)) { put(s+8,sw(s+8)-1); break; }
            } else return std::nullopt;
            if (pointer<0x273a2 || (pointer&1) || pointer-0x273a2>load.requested_bytes-2)
                return std::nullopt;
            std::size_t p=pointer-0x273a2;
            const auto take=[&](std::uint16_t& v) {
                if (p>load.requested_bytes-2) return false;
                v=w(p); p+=2; return true;
            };
            const auto take_long=[&](std::uint32_t& v) {
                if (p>load.requested_bytes-4) return false;
                v=l(p); p+=4; return true;
            };
            bool done=false;
            while (!done) {
                if (!budget--) return std::nullopt;
                std::uint16_t op,a,c,d,e; std::uint32_t address;
                if (!take(op)) return std::nullopt;
                switch (op) {
                case 0: put(s+6,0); ptr(s+16,0); done=true; break;
                case 1: if (!take(a)) return std::nullopt; put(s,a); break;
                case 2: if (!take(a)||!take(c)) return std::nullopt; put(s+2,a); put(s+4,c); break;
                case 3: if (!take(a)) return std::nullopt; put(s+6,3); put(s+8,a); done=true; break;
                case 4:
                    if (!take(a) || 0xa8cU+static_cast<unsigned>(a)*32U>load.requested_bytes-32)
                        return std::nullopt;
                    next.frame.palette_address=0x273a2+0xa8c+a*32U;
                    for (unsigned i=0;i<16;++i) next.frame.palette[i]=w(0xa8c+a*32U+i*2U);
                    break;
                case 5: if (!take(a)||!take(c)) return std::nullopt;
                    put(s+6,5); put(s+8,a); put(s+10,c); done=true; break;
                case 6: if (!take(a)||!take(c)||!take(d)||!take(e)) return std::nullopt;
                    put(s+6,6); put(s+8,a); put(s+10,c); put(s+12,d); put(s+14,e);
                    done=true; break;
                case 7: if (!take(a)) return std::nullopt; put(s+2,sw(s+2)+a); break;
                case 8: if (!take(a)) return std::nullopt; put(s+4,sw(s+4)+a); break;
                case 12:
                    if (!take_long(address) || address>load.requested_bytes-2 || (address&1))
                        return std::nullopt;
                    ptr(s+20,0x273a2+static_cast<std::uint32_t>(p)); p=address; break;
                case 13:
                    address=(static_cast<std::uint32_t>(sw(s+20))<<16U)|sw(s+22);
                    if (address<0x273a2 || (address&1) || address-0x273a2>load.requested_bytes-2)
                        return std::nullopt;
                    p=address-0x273a2; break;
                case 14: if (!take(a) || a>255) return std::nullopt;
                    next.frame.display_flag=static_cast<std::uint8_t>(a); break;
                default: return std::nullopt;
                }
            }
            if (sw(s+6)) ptr(s+16,0x273a2+static_cast<std::uint32_t>(p));
            else break;
        }
    }
    std::array<std::uint8_t,32000> scratch{};
    for (std::size_t s=0;s<slots.size();s+=24) {
        auto key=sw(s);
        if (!sw(s+6) || key==255) continue;
        const auto x=sw(s+2), y=sw(s+4);
        if (key==0xffff) {
            if (!next.saved_height || y>=200) return std::nullopt;
            const auto rows=std::min(next.saved_height,200U-y);
            std::copy_n(next.saved.begin(),rows*160U,next.frame.screen.begin()+y*160U);
            continue;
        }
        const bool special=(key&0x8000U)!=0, save=(key&0x4000U)!=0;
        if ((key&0x3f00U) || (key&255U)>127 || (!special && key>127)
            || (save && !special) || x>=20 || y>=200) return std::nullopt;
        const auto source=static_cast<std::size_t>(0x1872)+l(0x1772+(key&255U)*4);
        if (source>load.requested_bytes-4) return std::nullopt;
        const unsigned width=w(source), hw=w(source+2), height=hw&255U;
        const bool planar=(hw&0x8000U)!=0;
        if (!width || width>80 || !height || height>200 || (planar && (width%4 || hw!=(0x8000U|height)))
            || (!planar && hw!=height) || (special && width%4)) return std::nullopt;
        const unsigned rows=special?height:std::min(height,200U-y);
        const auto total=static_cast<std::size_t>(width)*rows;
        std::size_t p=source+4, emitted=0;
        const auto emit=[&](std::uint8_t hi,std::uint8_t lo) {
            std::size_t at;
            if (special && planar) {
                const auto plane_words=static_cast<std::size_t>(width/4)*rows;
                const auto plane=emitted/plane_words, within=emitted%plane_words;
                at=(within/(width/4))*160+(within%(width/4))*8+plane*2;
            } else if (special) at=(emitted/width)*160+(emitted%width)*2;
            else if (planar) {
                const auto plane_words=static_cast<std::size_t>(width/4)*rows;
                const auto plane=emitted/plane_words, within=emitted%plane_words;
                at=(y+within/(width/4))*160+x*8+(within%(width/4))*8+plane*2;
            } else at=(y+emitted/width)*160+x*8+(emitted%width)*2;
            auto& target=special?scratch:next.frame.screen;
            if (at+1<target.size()) { target[at]=hi; target[at+1]=lo; }
            ++emitted;
        };
        while (emitted<total) {
            if (p>=load.requested_bytes) return std::nullopt;
            const auto tag=b[p++]; std::size_t count=tag&63U;
            if (!count && !special && tag<128) return std::nullopt;
            if (tag<64) {
                if (!count) count=256;
                for (std::size_t n=0;n<count && emitted<total;++n) {
                    if (p+2>load.requested_bytes) return std::nullopt;
                    const auto hi=b[p++],lo=b[p++]; emit(hi,lo);
                }
            } else if (tag<128) {
                if (!count) count=65536;
                if (p>=load.requested_bytes) return std::nullopt;
                const auto v=b[p++];
                for (std::size_t n=0;n<count && emitted<total;++n) emit(v,v);
            } else {
                if (tag<192) {
                    if (p>=load.requested_bytes) return std::nullopt;
                    count=(count<<8U)|b[p++];
                }
                if (!count) count=65536;
                if (p+2>load.requested_bytes) return std::nullopt;
                const auto lo=b[p++],hi=b[p++];
                for (std::size_t n=0;n<count && emitted<total;++n) emit(hi,lo);
            }
        }
        if (special) {
            for (unsigned row=0;row<height && y+row<200;++row)
                for (unsigned group=0;group<width/4;++group) {
                    std::uint16_t mask=0; std::array<std::uint16_t,4> planes{};
                    for (unsigned plane=0;plane<4;++plane) {
                        const auto at=row*160+group*8+plane*2;
                        planes[plane]=static_cast<std::uint16_t>((scratch[at]<<8U)|scratch[at+1]);
                        mask|=planes[plane];
                    }
                    for (unsigned plane=0;plane<4;++plane) {
                        const auto at=(y+row)*160+x*8+group*8+plane*2;
                        if (at+1>=32000) continue;
                        auto& screen=next.frame.screen;
                        const auto prev=static_cast<std::uint16_t>((screen[at]<<8U)|screen[at+1]);
                        const auto value=static_cast<std::uint16_t>((prev&~mask)|planes[plane]);
                        screen[at]=static_cast<std::uint8_t>(value>>8U); screen[at+1]=static_cast<std::uint8_t>(value);
                    }
                }
        }
        if (save) {
            if (height>200-y) return std::nullopt;
            next.saved_height=height;
            std::copy_n(next.frame.screen.begin()+y*160U,height*160U,next.saved.begin());
            put(s,0xffff);
        }
    }
    return next;
}
} // namespace eon
