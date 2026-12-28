#pragma once

#include "engine/deuteros_atari_startup_clock_seed.hpp"
#include "engine/deuteros_atari_startup_cursor.hpp"
#include "engine/deuteros_atari_startup_text_commands.hpp"
#include "engine/deuteros_atari_startup_map_continuation.hpp"
#include "engine/deuteros_atari_startup_post_resource_prefix.hpp"

namespace eon {

struct AtariStartupMapCursorReceipt {
    std::uint32_t stop_before_address;
    AtariStartupCursorReceipt cursor;
    std::uint32_t score;
};

// $171f6..$17224 after the eight source map blocks. The initial
// cursor background is admitted only if its gathered bytes match the
// independently observed source screen. The text and input remain pending.
class AtariStartupMapToCursorProjection {
public:
    // $17224 calls $17b18 with D0=5 after the comparison at $17208.
    // The following graphics and input services remain outside this receipt.
    [[nodiscard]] static std::optional<AtariStartupTextCommandReceipt> project_foreground_text(AtariReloadRam& ram) {
        const auto code=ram.read(0x17224,6);
        if (!ram.startup_cursor_projected_ || ram.startup_foreground_text_projected_
            || ram.callback_pending_ || !code
            || to_hex(sha256(*code))!="670af3e6b94a3bcfbb0358cce81529fecf3cef51cca202d721900dadeb073191")
            return std::nullopt;
        const auto text=AtariStartupTextCommandProjection::string(
            ram.bytes_,ram.owned_,5,ram.selection_);
        if (!text) return std::nullopt;
        auto next=ram;
        for (const auto& w:text->writes) {
            const std::array<std::uint8_t,1> value{w.value}; next.store(w.address,value);
        }
        next.longword(0x178dc,text->cursor); next.longword(0x178e0,text->line_start);
        next.longword(0x178d4,text->foreground); next.longword(0x178d8,text->background);
        next.startup_foreground_text_projected_=true;
        ram=std::move(next);
        return text;
    }

    [[nodiscard]] static std::optional<AtariStartupMapCursorReceipt> project(AtariReloadRam& ram) {
        if(!ram.startup_numeric_projected_ || !ram.startup_random_seeded_
            || ram.startup_map_blocks_completed_!=8 || ram.startup_cursor_projected_
            || ram.callback_pending_) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a) return false;
            if(to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if(!admit(0x17206,0x0a,"96698d5c23a40388b3eff79fadb602a6092a9309e8461ae357c9a751c18a9704")
            || !next.read(0x2c056,4) || next.long_at(0x2c056)!=0x71100
            || !next.read(0xb78e,4) || !next.read(0x17fc2,2) || !next.read(0x17fc8,2)
            || !next.read(0x17fd3,0x12) || !next.read(0x170f4,2)
            || next.word(0x17fc2)!=320 || next.word(0x17fc8)!=96
            || next.bytes_[0x17fd3]!=0 || next.bytes_[0x17fd4]!=1
            || next.word(0x170f4)!=1)
            return std::nullopt;
        constexpr std::uint32_t destination=0x748f0;
        std::array<std::uint8_t,256> background{};
        for(unsigned row=0;row<16;++row)
            std::copy_n(next.bytes_.begin()+destination+row*160,16,background.begin()+row*16);
        if(to_hex(sha256(background))!="190d9841fafede2748cac5bc4dd499595507ec76626d8ba21db4fdb73e5e4b1c")
            return std::nullopt;
        for(unsigned row=0;row<16;++row)
            std::fill_n(next.owned_.begin()+destination+row*160,16,1);
        AtariStartupCursorState cursor{next.word(0x17fc2),next.word(0x17fc8),
            next.long_at(0x17fd6),next.bytes_[0x17fd3],next.bytes_[0x17fd4]};
        const auto drawn=AtariStartupCursorProjection::project(next,cursor);
        if(!drawn || drawn->destination!=destination) return std::nullopt;
        const std::array<std::uint8_t,2> cursor_flags{cursor.drawn,cursor.enabled};
        next.store(0x17fd3,cursor_flags);
        // $171fc copies the score; $17206 compares the immediate 5
        // against $170f4 and takes the branch to $17224.
        const auto score=next.long_at(0xb78e);
        if(next.long_at(0x17202)!=0x1426c) return std::nullopt;
        next.longword(next.long_at(0x17202),score);
        ram=std::move(next);
        return AtariStartupMapCursorReceipt{0x17224,*drawn,score};
    }
};

} // namespace eon
