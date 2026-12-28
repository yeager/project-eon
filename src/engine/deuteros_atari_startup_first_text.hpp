#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_startup_pre_vbl.hpp"
#include "engine/deuteros_atari_startup_text_commands.hpp"
#include "engine/deuteros_atari_startup_timer_initialization.hpp"
#include "engine/deuteros_atari_startup_prelude_sound.hpp"

namespace eon {

struct AtariStartupFirstTextReceipt {
    std::uint32_t stop_before, prelude_cursor, prelude_line;
    std::vector<AtariStartupTextByteWrite> string_writes, compressed_writes;
};

// Projects only the text-state effects of the last prelude message and the
// two direct text passes at $18fbc. Prelude pixels, sound, timing and the
// remaining $18f6e services are deliberately outside this receipt.
class AtariStartupFirstTextProjection {
public:
    // $16e52, $170be and the final $279c0 text call precede $171a2.
    // This projects the text registers only. The screen clear, prelude
    // pixels and other preamble services have separate ownership.
    [[nodiscard]] static bool project_prelude(AtariReloadRam& ram,
        const AtariReloadMenuMachine& machine) {
        if(!ram.graphics_projected_ || ram.callback_pending_
            || ram.startup_entry_projected_ || ram.startup_text_prelude_projected_
            || ram.selection_<1 || ram.selection_>3
            || machine.selection_25d8!=ram.selection_ || machine.screen_25f4!=0x71100
            || !machine.ram.contains(machine.screen_25f4,32000)
            || !ram.read(0x16e4e,0x20) || !ram.read(0x178f6,1)
            || !ram.read(0x17904,8)) return false;
        auto next=ram;
        if(!AtariStartupCursorEnableProjection::project(next)) return false;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        constexpr const char* tables[]={
            "af6350d91396545bdbf319828062a04c0a150e65e41eea31978c8959880d2b90",
            "18ebe6eafc684562757dd0362ed1515671d2454f3b1d4cce589095946a0c88f7",
            "517379fb72e7a7f02979f3eb445c56b63a3613e3410126e7029c9340b7a4728c"};
        constexpr std::uint32_t addresses[]={0x15cd0,0x15e30,0x15e9f};
        constexpr const char* streams[]={
            "fb4895bea6e9ce3d8d763ff7ad2a6649c12ca2e5cb92f480c9b74495f8b9120c",
            "7121c38e7a25bccf7c0d195033c19237c79a33aec937d960b71d661dcf6547df",
            "866a63a2fd1f7ca9137361b04f90c4ddd7894e53e163fcce075af5747bcad64f"};
        const unsigned lang=next.selection_-1;
        if(!admit(0x16e4e,0x20,"67838fc6d0cc64bd93e199539fe3bc7f6e23ed556d39807945c9a11d7b31120b")
            || !admit(0x170b8,0xe,"70dd5f6a8238cb36cb6b3c95f4922198e1264e9bb9868302121b820448a79770")
            || !admit(0x279c0,0xa,"690ec134185fe69a84e3a773f6a3d76154fdc8e841d9733a1a630d6b04d9ed5c")
            || !admit(0x17b30,0x1c,"aec440577853f4b3de2a35f0b83638e9b1d29c78481c23de2d780e20a4ccd10f")
            || !admit(0x17954,0x1a,"fe3054eb9d77efc1ea8e2fb80480bd5ac2ef8a3d7607ebaed0d257cb4d941c25")
            || !admit(0x1796e,0xe6,"2a22e6648fd27c3c125d83a36f603db0c4b938b46acee57144dafd59c98e01eb")
            || !admit(0x17920,0x34,"897356809272d3bf481e9ff3d5857357bef4c5600dcc2ba16a02fa93d65c84d6")
            || !admit(0x144cc,0x300,tables[lang])
            || !admit(addresses[lang],0x100,streams[lang])) return false;
        const auto screen=machine.screen_25f4;
        next.longword(0x16e40,screen); next.longword(0x16e3c,screen);
        const auto table=next.long_at(0x170ba);
        const auto index=next.word(0x279c2);
        if(table!=0x144cc || index!=0x153 || next.bytes_[0x178f6]
            || next.long_at(0x17904)!=0x173d6 || next.long_at(0x17908)!=1) return false;
        next.longword(0x178e4,table);
        const std::array<std::uint8_t,1> flag{0xff};
        next.store(0x178f4,flag);
        const auto source=table+static_cast<std::int16_t>(next.word(table+index*2));
        if(source!=addresses[lang]) return false;
        std::optional<std::uint32_t> cursor,line,fg,bg;
        auto p=source;
        unsigned glyphs=0;
        // $16e5e..$16e6c clears 8000 longwords before the prelude.
        const std::array<std::uint8_t,32000> black{};
        next.store(screen,black);
        if (!admit(0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !next.read(0x178f6,1) || next.bytes_[0x178f6]) return false;
        const auto glyph=[&](std::uint8_t ch) {
            if(!cursor || !fg || !bg || ++glyphs>512 || *cursor<screen
                || *cursor-screen+7*160+6>=32000) return false;
            next.longword(0x178dc,*cursor); next.longword(0x178d4,*fg); next.longword(0x178d8,*bg);
            // $17954 selects the typewriter wrapper. Its inner $17ba0
            // glyph writer is identical to the direct glyph path.
            const auto mode=next.bytes_[0x178f4];
            const std::array<std::uint8_t,1> direct{0}, restore{mode};
            next.store(0x178f4,direct);
            const auto written=AtariStartupTextGlyphProjection::project(next.bytes_,next.owned_,ch);
            next.store(0x178f4,restore);
            if(!written) return false;
            for(const auto& w:written->writes) next.store(w.address,std::span(&w.value,1));
            cursor=written->next_cursor;
            return true;
        };
        bool ended=false;
        for(unsigned step=0;step<256 && p<source+0x100;++step) {
            const auto op=next.bytes_[p++];
            if(!op) { ended=true; break; }
            if(op==0x10 || op==0x11) {
                if(p>=source+0x100) return false;
                const auto color=0x17854U+(next.bytes_[p++]&15U)*8U;
                (op==0x10 ? fg : bg)=color;
            } else if(op==0x16) {
                if(p+2>source+0x100) return false;
                const unsigned x=next.bytes_[p++], y=next.bytes_[p++];
                cursor=screen+std::min(y,48U)*640U+(x/2U)*8U+(x&1U);
            } else if(op==7) {
                if(!cursor) return false;
                line=cursor;
            } else if(op==8) {
                if(!line) return false;
                cursor=*line+0x500; line=cursor;
            } else if(op>=0x20 && op<0x90) {
                if(!glyph(next.bytes_[p-1])) return false;
            } else return false;
        }
        if(!ended || !cursor || !line || !fg || !bg) return false;
        next.longword(0x178dc,*cursor); next.longword(0x178e0,*line);
        next.longword(0x178d4,*fg); next.longword(0x178d8,*bg);
        if(!AtariStartupTimerInitialization::project(next)) return false;
        if(!AtariStartupPreludeSoundProjection::project(next)) return false;
        next.startup_text_prelude_projected_=true;
        ram=std::move(next);
        return true;
    }

    // Compatibility projection. The split API exposes the source return
    // between the two text services for interrupt-aware callers.
    [[nodiscard]] static std::optional<AtariStartupFirstTextReceipt> project(AtariReloadRam& ram) {
        auto next=ram;
        auto first=project_string_pass(next);
        if(!first) return std::nullopt;
        auto second=project_compressed_pass(next);
        if(!second) return std::nullopt;
        first->stop_before=0x18fd6;
        first->compressed_writes=std::move(*second);
        ram=std::move(next);
        return first;
    }

    [[nodiscard]] static std::optional<AtariStartupFirstTextReceipt> project_string_pass(AtariReloadRam& ram) {
        if(!ram.second_resource_projected_ || !ram.startup_text_prelude_projected_ || ram.callback_pending_
            || ram.startup_first_text_projected_ || ram.startup_string_pass_projected_
            || ram.selection_<1 || ram.selection_>3
            || !ram.read(0x16e40,4) || ram.long_at(0x16e40)!=0x71100
            || !ram.read(0x11646,2) || !ram.read(0x178f6,1)
            || !ram.read(0x17904,8)) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        // These ranges were compared at the source entry for all three
        // language selections. The language image itself is never modified.
        constexpr const char* tables[]={
            "af6350d91396545bdbf319828062a04c0a150e65e41eea31978c8959880d2b90",
            "18ebe6eafc684562757dd0362ed1515671d2454f3b1d4cce589095946a0c88f7",
            "517379fb72e7a7f02979f3eb445c56b63a3613e3410126e7029c9340b7a4728c"};
        constexpr std::uint32_t prelude_address[]={0x15cd0,0x15e30,0x15e9f};
        constexpr const char* streams[]={
            "fb4895bea6e9ce3d8d763ff7ad2a6649c12ca2e5cb92f480c9b74495f8b9120c",
            "7121c38e7a25bccf7c0d195033c19237c79a33aec937d960b71d661dcf6547df",
            "866a63a2fd1f7ca9137361b04f90c4ddd7894e53e163fcce075af5747bcad64f"};
        constexpr std::uint32_t string_address[]={0x156fc,0x157fe,0x1582b};
        constexpr const char* strings[]={
            "f75ad3bc713ab219a4bb01c48d01a9b23e08db95d5aaafb6f565a15caad809f4",
            "e652078b514eb5713cbd260bfb9f3a413c51d77ec46f00e338be381e4b83561e",
            "a281ef0066fad207cac46bb3948193fb23c1a094735b9740af2f4dbee3fc26c7"};
        constexpr std::uint32_t compressed_address[]={0x16d03,0x16cff,0x16d00};
        constexpr const char* compressed[]={
            "be5ac6d103f5e57689d4989a66da61f43feee5c362aafd3d126e6093c9b67d2b",
            "a22f443dad440c91eda8804dc680bb810dcf82e79a4c58b0e4e84b287f41fd53",
            "e2acb015dc27b72b4406187010fdad8ff3e3dd753751087d84e23f62da97d6f0"};
        const unsigned lang=next.selection_-1;
        if(!admit(0x170b8,0xe,"70dd5f6a8238cb36cb6b3c95f4922198e1264e9bb9868302121b820448a79770")
            || !admit(0x279c0,0xa,"690ec134185fe69a84e3a773f6a3d76154fdc8e841d9733a1a630d6b04d9ed5c")
            || !admit(0x17b30,0x1c,"aec440577853f4b3de2a35f0b83638e9b1d29c78481c23de2d780e20a4ccd10f")
            || !admit(0x17954,0x1a,"fe3054eb9d77efc1ea8e2fb80480bd5ac2ef8a3d7607ebaed0d257cb4d941c25")
            || !admit(0x1796e,0xe6,"2a22e6648fd27c3c125d83a36f603db0c4b938b46acee57144dafd59c98e01eb")
            || !admit(0x17920,0x34,"897356809272d3bf481e9ff3d5857357bef4c5600dcc2ba16a02fa93d65c84d6")
            || !admit(0x144cc,0x300,tables[lang])
            || !admit(prelude_address[lang],0x100,streams[lang])
            || !admit(0x144cc,0x200,lang==0
                ? "962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11"
                : lang==1 ? "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555"
                : "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44")
            || !admit(0x168cc,0x200,lang==0
                ? "5c15e41bef412170d78527f4ab33d9b75b301e3c7d9e0ba531133a7729375a21"
                : lang==1 ? "713c159f2274d470763e20c93db9428aea99e07ef5d549905ed66ba34ce06718"
                : "187a4845c9b01dd9f0ab135c825b0430854dd2426820be815c33bd8af42d18f5")
            || !admit(string_address[lang],0x100,strings[lang])
            || !admit(compressed_address[lang],0x100,compressed[lang])
            || !admit(0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !admit(0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !admit(0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !admit(0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !admit(0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !admit(0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !admit(0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !admit(0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || !admit(0x17ebe,0xc0,"a3ab4f28868c3bdc86a6bc2fa4c14a07f28875cb7d134c9e043d4f5577b4af4b")
            || !admit(0x17e94,0x20,"c78110568cf04fe18f72181b38ac7b44f56649de55125f84a2e56f5cfaec5560")
            || !admit(0x171ce,0x14,"4e7874b9f6de21c28aacf109695ff3308590ddd8dd1ae09c9d2b7189184a204e")
            || !admit(0x18f6e,0x4e,"92914e0d826f974387750022a2654246ccdd5f6d882fbece12d06e7ea99ca3c2")
            || !admit(0x18fc6,0x10,"51823dddd98f0462a84c582068dd18a9a2611d4a315d8a9b11246107bd3af40f"))
            return std::nullopt;
        if(!next.read(0x178d4,16) || !next.read(0x178e4,4)
            || !next.read(0x178f4,1) || next.long_at(0x178e4)!=0x144cc
            || next.bytes_[0x178f4]!=0xff) return std::nullopt;
        const std::optional<std::uint32_t> cursor=next.long_at(0x178dc);
        const std::optional<std::uint32_t> line=next.long_at(0x178e0);
        // $171ce sets D0=0 before the first $18f6e call.
        if((next.word(0x171ce)&0xffU)!=0) return std::nullopt;
        next.word_at(0xb006,0); next.longword(0xb052,0xb050);
        next.longword(0xb01a,0xb008); next.longword(0xb036,0xb024);
        next.word_at(0xb126,next.word(0x11646)); next.longword(0xb04c,0xb03a);
        const auto first=AtariStartupTextCommandProjection::string(next.bytes_,next.owned_,0xf9,next.selection_);
        if(!first) return std::nullopt;
        const std::array<std::uint8_t,1> cleared{0};
        next.store(0x178f4,cleared);
        const auto apply=[&](const AtariStartupTextCommandReceipt& r) {
            for(const auto& w:r.writes) {
                const std::array<std::uint8_t,1> b{w.value}; next.store(w.address,b);
            }
            next.longword(0x178dc,r.cursor); next.longword(0x178e0,r.line_start);
            next.longword(0x178d4,r.foreground); next.longword(0x178d8,r.background);
        };
        apply(*first);
        next.startup_string_pass_projected_=true;
        ram=std::move(next);
        return AtariStartupFirstTextReceipt{0x18fc6,*cursor,*line,first->writes,{}};
    }

    [[nodiscard]] static std::optional<std::vector<AtariStartupTextByteWrite>>
    project_compressed_pass(AtariReloadRam& ram) {
        if(!ram.startup_string_pass_projected_ || ram.startup_first_text_projected_
            || ram.callback_pending_ || ram.selection_<1 || ram.selection_>3) return std::nullopt;
        const auto code=ram.read(0x18fc6,0x10);
        if(!code || to_hex(sha256(*code))!="51823dddd98f0462a84c582068dd18a9a2611d4a315d8a9b11246107bd3af40f")
            return std::nullopt;
        auto next=ram;
        const auto second=AtariStartupTextCommandProjection::compressed(
            next.bytes_,next.owned_,0xa0,next.selection_);
        if(!second) return std::nullopt;
        for(const auto& w:second->writes) {
            const std::array<std::uint8_t,1> b{w.value}; next.store(w.address,b);
        }
        next.longword(0x178dc,second->cursor); next.longword(0x178e0,second->line_start);
        next.longword(0x178d4,second->foreground); next.longword(0x178d8,second->background);
        next.startup_first_text_projected_=true;
        ram=std::move(next);
        return second->writes;
    }
};

} // namespace eon
