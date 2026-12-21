#pragma once

#include "engine/deuteros_atari_startup_first_text.hpp"
#include "engine/deuteros_atari_startup_sprite_draw.hpp"

namespace eon {

// The initial and startup-tail score branches. The caller separately
// projects the intervening $18cfe sprite pass and startup tail.
class AtariStartupScoreProjection {
public:
    [[nodiscard]] static bool prepare(AtariReloadRam& ram) {
        if(!ram.startup_first_text_projected_ || ram.callback_pending_
            || ram.startup_score_dispatch_projected_ || ram.sprite_draw_projected_) return false;
        auto next=ram;
        if(!admit(next,0x18fd6,0x24,"55191cda60f90db232af3f8fd3aff70f06b5fcf9a0f6745a15e4eeb294e32793")
            || !admit(next,0x1ad3c,0xe,"ebb2c078a722992a34f093dda157635cece0d251683f6b81ee4410047b35559d")
            || !admit(next,0xb792,4,"c990e6ae214d4a981d81c331f61dd301f6058c6ce456884d0bd27dea710837d9")
            || !admit(next,0xb7f6,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || next.word(0xb006)!=0 || next.bytes_[0xb7f6]) return false;
        next.longword(0xb78e,next.long_at(0xb792));
        next.startup_score_dispatch_projected_=true;
        ram=std::move(next);
        return true;
    }

    [[nodiscard]] static bool project(AtariReloadRam& ram) {
        return project_impl(ram,false);
    }

    [[nodiscard]] static bool project_repeat(AtariReloadRam& ram) {
        return project_impl(ram,true);
    }

private:
    [[nodiscard]] static bool project_impl(AtariReloadRam& ram,bool repeat) {
        if(!ram.startup_score_dispatch_projected_ || !ram.sprite_draw_projected_
            || ram.callback_pending_
            || (repeat ? (!ram.startup_tail_projected_ || !ram.startup_score_projected_
                           || ram.startup_score_repeat_projected_)
                       : ram.startup_score_projected_)) return false;
        auto next=ram;
        if(!admit(next,0x18d48,0xc8,"37f2476a4d6da48065e6da91827a2919907c542dfa3a7da178d0a223746f4018")
            || !admit(next,0x18b92,48,"339dc2dc024722830c6e86462a26d7efeca293ca1f9f7ffec9784870fbd9ae38")
            || !admit(next,0x2ca8e,0x96,"e4acfff57840a8777b3a5580397224553df9b30f4679715a2ec5adce656360fd")
            || !admit(next,0x2c728,14,"7409d011a524a79cf6d154d81c7ac471a69f29e960e1551293dab76f8a961fc7")
            || !admit(next,0x2d04a,4,"9315b3ee64db032bb47120d31d00c8f815347f9431ec0aaeac4775e814b20b9a")
            || !admit(next,0x2d26a,4,"8ef8583ad617acfa119879f929508c442f9dc8fd1568209393673d4b75b46048")
            || !admit(next,0x61df0,8,"7056103f4df9ff8ed478abed0dd9cffff8385cbd18377665e026c532e9d57d43")
            || !admit(next,0x1a412,4,"f1c78ccc70a7fe1f35d77bc7c58186c3c04aec164b564c3c626b1f6f23b77581")
            || !admit(next,0x1967e,4,"199aad5ef7be8b2c4fd92b3a861cdaf5f7cd56622caa991a81c603594b24516e")
            || !admit(next,0xb020,4,"e75407f9270a4a413b0f73b224e70c948491e62d809174047e697f5aa74c72fb")
            || !admit(next,0xb01e,2,"5e5c0068d905404b460383a94fd59017c4628df6432916ffcf3be3ada4be7f5d")
            || !admit(next,0x11d1e,4,repeat
                ? "76b565091400c9c19b151ad117101c380fdbc49557064db8e049c694c7e196bc"
                : "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
            || !next.read(0x16e40,4) || next.long_at(0x16e40)!=0x71100
            || next.long_at(0x1a412)!=0x1967e || next.long_at(0x1967e)!=0xb020
            || next.long_at(0xb020)!=0xb01e || next.word(0xb01e)!=0xbc1
            || next.long_at(0x11d1e)!=(repeat ? 0x11dc6U : 0U) || next.word(0x2c728)!=0xbd
            || next.word(0x2c72a) || next.word(0x2c72c)!=184
            || next.long_at(0x2c72e) || next.word(0x2c732)!=0x1f3e
            || next.word(0x2c734)!=160 || next.word(0x61df0)!=12
            || next.word(0x61df2)!=0x8010
            || 0x2d2c6U+next.long_at(0x2d26a)!=0x61df0) return false;
        // The second $18dd6 reads the map flag through $11d1e. Its
        // value is below eight, so the optional sprite call is skipped.
        if (repeat && (!admit(next,0x11eb4,1,
                "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || next.bytes_[0x11eb4]>=8)) return false;
        const auto background=AtariStartupPlanarRle::decode<384>(*next.read(0x61df0,8));
        if(!background) return false;
        struct Write { std::uint32_t address; std::uint8_t value; };
        std::vector<Write> writes;
        writes.reserve(2688);
        constexpr std::uint32_t screen=0x71100;
        for(unsigned plane=0;plane<4;++plane)
            for(unsigned row=0;row<16;++row)
                for(unsigned col=0;col<3;++col)
                    for(unsigned byte=0;byte<2;++byte)
                        writes.push_back({screen+184*160+plane*2+row*160+col*8+byte,
                            (*background)[((plane*16+row)*3+col)*2+byte]});
        std::vector<std::uint8_t> source_evidence;
        const auto bank=0x2d2c6U+next.long_at(0x2d04a)+4;
        const auto score=next.word(0xb01e);
        for(unsigned i=0;i<12;++i) {
            unsigned tile=next.word(0x18b92+i*4);
            const auto position=next.word(0x18b94+i*4);
            if(!(score&(1U<<i))) {
                if(i==6 || i==7) continue;
                tile=0x26;
            }
            const auto src=bank+(tile/10)*12+(tile%10)*0x400;
            const unsigned high=position>>8U;
            const auto dst=screen+(high&0x7eU)*4+(high&1U)+(position&255U)*160;
            for(unsigned row=0;row<16;++row) {
                const auto at=src+row*64;
                if(at>next.bytes_.size() || 12>next.bytes_.size()-at) return false;
                const auto bytes=std::span(next.bytes_).subspan(at,12);
                source_evidence.insert(source_evidence.end(),bytes.begin(),bytes.end());
                // Admitted atomically with the complete source-evidence hash.
                std::fill_n(next.owned_.begin()+at,12,1);
                auto dest=dst+row*160;
                for(unsigned col=0;col<3;++col) {
                    for(unsigned plane=0;plane<4;++plane)
                        writes.push_back({dest+plane*2,bytes[col*4+plane]});
                    ++dest;
                    if(!(dest&1U)) dest+=6;
                }
            }
        }
        if(writes.size()!=2688 || to_hex(sha256(source_evidence))!=
            "ef3f8ac5b9b234c305c20e967c7c3c5712caa0deed51dc1ce7e5371504ec9df7") return false;
        std::sort(writes.begin(),writes.end(),[](auto a,auto b){return a.address<b.address;});
        std::vector<std::uint8_t> pixels;
        for(std::size_t i=0;i<writes.size();++i) {
            const auto w=writes[i];
            if(w.address<screen || w.address>=screen+32000
                || (i && writes[i-1].address==w.address)) return false;
            pixels.push_back(w.value);
        }
        // Independently observed $18d48 screen writes, ordered by address.
        if(to_hex(sha256(pixels))!="22bd950fe45d7d830cf5fb7bdd1034921c0b7f35bf2db737fb3c2bd243c237f7")
            return false;
        next.longword(0x178d4,0x178cc);
        next.word_at(0x2c728,0xbd);
        next.word_at(0x2c046,12); next.word_at(0x2c048,0x8010);
        next.word_at(0x2c04a,3); next.word_at(0x2c04c,16);
        for(const auto w:writes) next.store(w.address,std::span(&w.value,1));
        if (repeat) next.startup_score_repeat_projected_=true;
        else next.startup_score_projected_=true;
        ram=std::move(next);
        return true;
    }

    static bool admit(AtariReloadRam& ram,std::uint32_t a,std::size_t n,const char* hash) {
        if(a>ram.bytes_.size() || n>ram.bytes_.size()-a
            || to_hex(sha256(std::span(ram.bytes_).subspan(a,n)))!=hash) return false;
        std::fill_n(ram.owned_.begin()+a,n,1);
        return true;
    }
};

} // namespace eon
