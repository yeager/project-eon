#pragma once

#include "engine/deuteros_atari_startup_score.hpp"
#include "engine/deuteros_atari_startup_text_glyph.hpp"

namespace eon {

struct AtariStartupNumericReceipt {
    std::vector<AtariStartupTextByteWrite> writes;
    std::uint32_t stop_before_address;
};

// $1ad3c..$1adce. The coordinates and decimal separator are read
// from the owned source, and the number is read from $b78e. This
// service models the three coordinate resets and decimal routines only.
class AtariStartupNumericProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupNumericReceipt> project(AtariReloadRam& ram) {
        return project_impl(ram,false);
    }

    [[nodiscard]] static std::optional<AtariStartupNumericReceipt> refresh(AtariReloadRam& ram) {
        return project_impl(ram,true);
    }

private:
    [[nodiscard]] static std::optional<AtariStartupNumericReceipt> project_impl(AtariReloadRam& ram,bool refresh) {
        if(!ram.startup_score_repeat_projected_ || ram.startup_numeric_projected_!=refresh
            || ram.callback_pending_) return std::nullopt;
        auto next=ram;
        const auto admit=[&](std::uint32_t a,std::size_t n,const char* hash) {
            if(a>next.bytes_.size() || n>next.bytes_.size()-a
                || to_hex(sha256(std::span(next.bytes_).subspan(a,n)))!=hash) return false;
            std::fill_n(next.owned_.begin()+a,n,1);
            return true;
        };
        if(!admit(0x1ad3c,0x92,"60e51da4b6c1f62aaadee63cb8952c7eafef438b6ed9d2c59987450bc73ff10b")
            || !admit(0x1ad20,6,"93906e5161554081f1382e4097d86c9cca4845dc82cf2e77955c199c487ecf0e")
            || !admit(0x17916,0x32,"0f2edf78c6d842887ceb1720615f0a30c25a91a44bed85f36942be334be8b4df")
            || !admit(0x17a56,0x12,"dc05504ec1a86304649447d99661a0b6f83b7056edb6f1dce55f9c3d424d7938")
            || !admit(0x17e22,0x70,"a37600c292bcbbb7e48337613517f413c72790c78e9c181950e6f85ec91c2486")
            || !admit(0x1790c,0x0c,"9cce436336e1ce8b99f12e538a3e466cf1f5a2586afd385ca8ea90d529e01a90")
            || !admit(0x1796e,0x3c,"aeb9c87cc3c824667849320853e4e80c4bf2d823321d1fef6a1ab4b90cd19b4d")
            || !next.read(0xb78e,4) || !next.read(0xb7f6,1)
            || next.bytes_[0xb7f6]!=1 || !next.read(0x16e40,4)
            || next.long_at(0x16e40)!=0x71100) return std::nullopt;
        const auto value=next.long_at(0xb78e);
        const auto quotient=value/10000U, remainder=value%10000U;
        if(quotient>65535U) return std::nullopt; // DIVU overflow
        const auto first=(quotient%10U)*100U+remainder/100U;
        const auto second=remainder%100U, third=quotient/10U;
        if(third>9999U) return std::nullopt;
        next.longword(0x178d4,0x178cc);
        next.longword(0x178d8,0x17854);
        AtariStartupNumericReceipt receipt{{},0x171e4};
        const auto position=[&](unsigned index) {
            const auto xy=next.word(0x1ad20+index*2);
            next.word_at(0x17a54,xy);
            const unsigned x=xy>>8U, y=std::min<unsigned>(xy&255U,48U);
            next.longword(0x178dc,0x71100+y*640U+(x/2U)*8U+(x&1U));
        };
        const auto glyph=[&](std::uint8_t ch) {
            const auto g=AtariStartupTextGlyphProjection::project(next.bytes_,next.owned_,ch);
            if(!g) return false;
            for(const auto w:g->writes) {
                next.store(w.address,std::span(&w.value,1));
                receipt.writes.push_back(w);
            }
            next.longword(0x178dc,g->next_cursor);
            return true;
        };
        const auto decimal=[&](unsigned n,unsigned width,bool zero_pad) {
            unsigned divisor=1;
            for(unsigned i=1;i<width;++i) divisor*=10;
            bool significant=zero_pad;
            for(unsigned i=0;i<width;++i) {
                const auto digit=n/divisor;
                n%=divisor;
                significant=significant || digit!=0 || i+1==width;
                if(!glyph(static_cast<std::uint8_t>(significant ? '0'+digit : ' '))) return false;
                divisor/=10;
            }
            return true;
        };
        position(0);
        if(!decimal(first,3,true) || next.bytes_[0x1ada2]!=0x2e || !glyph(next.bytes_[0x1ada2]))
            return std::nullopt;
        position(1);
        if(!decimal(second,2,true)) return std::nullopt;
        position(2);
        if(!decimal(third,4,false)) return std::nullopt;
        const std::array<std::uint8_t,1> no_pad{0};
        next.store(0x17e0a,no_pad);
        next.startup_numeric_projected_=true;
        ram=std::move(next);
        return receipt;
    }
};

} // namespace eon
