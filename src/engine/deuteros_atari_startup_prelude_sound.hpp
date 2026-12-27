#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"

namespace eon {

// The preamble's non-space glyphs call $29fe2 with D0=$13 at $17b86.
// On this branch each call copies the same two tables and writes the same
// pointers and mask. With no intervening sound service, the effects are
// idempotent. This projects the final state, not the glyphs or audio timing.
class AtariStartupPreludeSoundProjection {
public:
    [[nodiscard]] static bool project(AtariReloadRam& ram) {
        if(!ram.startup_cursor_enabled_ || ram.startup_entry_projected_
            || ram.startup_prelude_sound_projected_ || ram.callback_pending_
            || !ram.read(0x4ba,4)) return false;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if(!admit(0x170c8,10,"4ae5127d2672082fc1f7b9b9b37aa0cf381924cb1141cbcb48eeae6cbb8d30ec")
            || !admit(0x2a182,0x18,"f2b6a0f68dea5e9bde170a33cf7d83b88ef8d5bcdb4bcd4e8b35890c3f858914")
            || !admit(0x2a176,10,"33854bb90749a7f9dd6dba4c9f0de7281cc254c5c6242d470b9600de327b2d46")
            || !admit(0x17b7e,0xe,"1330259fee74a60a3ea9f338a8c3604cbc8d7d2b8860f0315e590a55eee53789")
            || !admit(0x29fe2,0x194,"173d8abf63354a5be8d0a0b4f00dc18f22acf5a2b25196d0e34d7e693fdb3740")
            || !admit(0x29f12,4,"78261d1aa70c19c23030ff2491465d3492763dd780af715ae31a3a85bedcf3b9")
            || !admit(0x298a6,4,"e2afaadfcf68ad12fd6c76d38c64f0e582b18ab13204f7d3e4021058d15a6bd2")
            || !admit(0x298b2,0x20,"f1d62f059658c1ef8f2348283aa15d1114f5908046089ce5ef7b57184b5f8cfc")
            || !admit(0x2a996,16,"c5dc2eca1a20ed1e716b46f9d3bc8180b8a73317f40ebdc2fe0bd74ee8eb3362")
            || !admit(0x2b11a,0x24,"4245162523c02cdc2c107e5ac864cf82e69121836d3bbc2dcc6899ea6c00dac9")
            || !admit(0x2b13c,0x24,"2c7b5956514c40146361903d2ea2503d4120bc47df811d85244fff637fe49db2"))
            return false;
        if(next.long_at(0x170ca)!=0x2a866 || next.long_at(0x2a184)!=0x2a866
            || next.word(0x298a6)!=0 || next.word(0x2a996)!=0xffff) return false;
        next.longword(0x29f12,next.long_at(0x170ca));
        next.longword(0x29f12,next.long_at(0x2a184));
        next.longword(0x298ae,next.long_at(0x4ba));
        next.word_at(0x298a8,static_cast<std::uint16_t>(next.word(0x298a8)&next.word(0x2a998)));
        for(unsigned ch=0;ch<6;++ch) {
            const auto offset=next.word(0x2a99a+ch*2);
            if(offset&1U) continue;
            const auto source=next.long_at(0x29f12)+offset;
            if((ch!=4 || source!=0x2b11a) && (ch!=5 || source!=0x2b13c)) return false;
            const auto words=(static_cast<unsigned>(next.word(source))<<3U)+1;
            if(words!=17) return false;
            const auto destination=0x298d2U+ch*0xa0U;
            const auto data=next.read(source+2,words*2);
            if(!data) return false;
            next.longword(0x298b2U+ch*4,0);
            next.store(destination,*data);
            next.longword(0x298b2U+ch*4,destination);
        }
        next.startup_prelude_sound_projected_=true;
        ram=std::move(next);
        return true;
    }
};

} // namespace eon
