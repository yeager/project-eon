#pragma once

#include "engine/deuteros_atari_startup_resource_1e.hpp"

namespace eon {

// Explicit caller-owned source values. No historical input state is assumed.
struct AtariStartupCursorState {
    std::uint16_t x, y;
    std::uint32_t image;
    std::uint8_t drawn, enabled;
};

struct AtariStartupCursorReceipt {
    std::uint32_t destination, stop_before_address;
    std::size_t saved_bytes, written_bytes;
};

// Bounded first show through $1858e/$185a6/$18696. This projects the
// save-under and planar composition only. It does not establish that the
// intervening map generator or input service ran.
class AtariStartupCursorProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupCursorReceipt> project(
        AtariReloadRam& ram, AtariStartupCursorState& state) {
        if (!ram.startup_resource_1e_projected_ || ram.startup_cursor_projected_
            || ram.callback_pending_ || state.drawn || !state.enabled || state.image!=0x18502
            || state.y<7 || state.y>191 || state.x>639
            || !matches(ram,0x18502,0x3e,"6f39806e222975f792dad0c045c5c5241735039d20db29b7aa84d8dfa7ceb2b1")
            || !matches(ram,0x1858e,0xe,"afc28748bf30ec0867b340bff9191f961f35c8fa2b4cb1268c787af552144e94")
            || !matches(ram,0x185a6,0x34,"4e3e5fc4a2474589605d33242e05f27fa469aad793c7c09204a49228c4ad4b2c")
            || !matches(ram,0x18608,0x122,"52c92beed0ac1fe93cffe699fe70cb6dd276f96e36a80eebb936ad06ba3c4942")
            || !ram.read(0x2c056,4) || ram.long_at(0x2c056)!=0x71100)
            return std::nullopt;
        const unsigned half_x=state.x>>1U, shift=half_x & 15U;
        const unsigned column=(half_x & 0xfff0U)>>1U, row=state.y-7U;
        const auto dest=0x71100U+row*160U+column;
        // The source can span a scanline at the right edge. Admit only
        // rectangles wholly inside the owned screen allocation.
        if (dest+15U*160U+16U>0x78e00U) return std::nullopt;
        const auto image=*ram.read(0x18502,0x3e);
        std::array<std::uint8_t,256> saved{}, composed{};
        for (unsigned r=0;r<16;++r) {
            const auto background=ram.read(dest+r*160U,16);
            if (!background) return std::nullopt;
            std::copy(background->begin(),background->end(),saved.begin()+r*16);
            std::copy(background->begin(),background->end(),composed.begin()+r*16);
            if (r==15) continue;
            const auto bits=((static_cast<std::uint32_t>(image[r*2])<<8U)|image[r*2+1])<<16U;
            const auto mask=((static_cast<std::uint32_t>(image[r*2+0x20])<<8U)
                |image[r*2+0x21])<<16U;
            const auto pattern=bits>>shift, keep=~(mask>>shift);
            for (unsigned plane=0;plane<4;++plane) {
                const unsigned left=r*16+plane*2, right=left+8;
                const auto old=(static_cast<std::uint32_t>(composed[left])<<24U)
                    | (static_cast<std::uint32_t>(composed[left+1])<<16U)
                    | (static_cast<std::uint32_t>(composed[right])<<8U) | composed[right+1];
                const auto value=(old & keep)|pattern;
                composed[left]=static_cast<std::uint8_t>(value>>24U);
                composed[left+1]=static_cast<std::uint8_t>(value>>16U);
                composed[right]=static_cast<std::uint8_t>(value>>8U);
                composed[right+1]=static_cast<std::uint8_t>(value);
            }
        }
        ram.word_at(0x18600,half_x); ram.word_at(0x18602,row); ram.longword(0x18604,dest);
        ram.store(0x183f8,saved);
        for (unsigned r=0;r<15;++r)
            ram.store(dest+r*160U,std::span(composed).subspan(r*16U,16));
        state.drawn=1; state.enabled=0;
        ram.startup_cursor_projected_=true;
        return AtariStartupCursorReceipt{dest,0x1859a,256,240};
    }

    // VBL $185da erases the previous saved rectangle before $1859c
    // draws at the current IKBD position. Only in-screen rectangles are admitted.
    [[nodiscard]] static bool project_move(AtariReloadRam& ram,std::uint16_t x,std::uint16_t y) {
        if (!ram.startup_cursor_projected_ || ram.callback_pending_ || x>639
            || y<7 || y>191 || !ram.read(0x17fd3,2) || !ram.read(0x17fd6,4)
            || !ram.read(0x18600,8) || !ram.read(0x183f8,256)
            || ram.bytes_[0x17fd3]!=1 || ram.bytes_[0x17fd4]!=0
            || ram.long_at(0x17fd6)!=0x18502 || ram.long_at(0x2c056)!=0x71100)
            return false;
        const auto old=0x71100U+((ram.word(0x18600)&0xfff0U)>>1U)
            +ram.word(0x18602)*160U;
        if (old!=ram.long_at(0x18604) || old<0x71100 || old+15*160+16>0x78e00
            || to_hex(sha256(std::span(ram.bytes_).subspan(0x185da,0x26)))!="a105053ad51c76d995d28bb71cc5dd98d3fd4cf32092d401573d8bc377c26591"
            || !matches(ram,0x1865a,0x3c,"95cadc94cdac0652ac0313c7bf76546b7b0a7656ad4d96d3e07c18fb3f9454ef"))
            return false;
        auto next=ram;
        std::fill_n(next.owned_.begin()+0x185da,0x26,1);
        for(unsigned row=0;row<16;++row)
            next.store(old+row*160U,std::span(next.bytes_).subspan(0x183f8+row*16U,16));
        next.word_at(0x17fc2,x); next.word_at(0x17fc8,y);
        const std::array<std::uint8_t,1> hidden{0};
        next.store(0x17fd3,hidden);
        next.startup_cursor_projected_=false;
        AtariStartupCursorState cursor{x,y,0x18502,0,1};
        if (!project(next,cursor)) return false;
        const std::array<std::uint8_t,2> flags{cursor.drawn,cursor.enabled};
        next.store(0x17fd3,flags);
        ram=std::move(next);
        return true;
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram,std::uint32_t address,
        std::size_t size,const char* hash) {
        const auto bytes=ram.read(address,size);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon
