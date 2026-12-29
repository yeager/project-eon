#pragma once

#include "engine/deuteros_atari_startup_text_glyph.hpp"
#include <vector>

namespace eon {

struct AtariStartupTextCommandReceipt {
    std::vector<AtariStartupTextByteWrite> writes;
    std::uint32_t cursor, line_start, foreground, background;
};

// Bounded $17b18 and $17ebe paths for opaque, single-height text.
// The caller supplies owned RAM. All changes are staged locally and returned
// as a receipt. Unsupported commands, unowned reads and overflow fail closed.
class AtariStartupTextCommandProjection {
    class Context {
    public:
        Context(std::span<const std::uint8_t> ram,std::span<const std::uint8_t> owned)
            : bytes(ram.begin(),ram.end()), known(owned.begin(),owned.begin()+ram.size()) {}

        bool has(std::uint32_t a,std::size_t n) const {
            return a<=bytes.size() && n<=bytes.size()-a
                && std::all_of(known.begin()+a,known.begin()+a+n,
                    [](std::uint8_t v){return v!=0;});
        }
        bool matches(std::uint32_t a,std::size_t n,const char* hash) const {
            return has(a,n) && to_hex(sha256(std::span(bytes).subspan(a,n)))==hash;
        }
        std::uint32_t word(std::uint32_t a) const {
            return (std::uint32_t(bytes[a])<<8U)|bytes[a+1];
        }
        std::uint32_t longword(std::uint32_t a) const {
            return (word(a)<<16U)|word(a+2);
        }
        std::optional<std::uint32_t> relative(std::uint32_t base,std::uint32_t at) const {
            if(!has(at,2)) return std::nullopt;
            const auto displacement=static_cast<std::int16_t>(word(at));
            const auto target=std::int64_t(base)+displacement;
            if(target<0 || target>=std::int64_t(bytes.size())) return std::nullopt;
            return static_cast<std::uint32_t>(target);
        }
        void put(std::uint32_t a,std::uint32_t v) {
            for(unsigned i=0;i<4;++i) {
                bytes[a+i]=static_cast<std::uint8_t>(v>>(24U-i*8U));
                known[a+i]=1;
            }
        }
        bool glyph(std::uint8_t ch) {
            if(++glyph_count>512) return false;
            const auto glyph=AtariStartupTextGlyphProjection::project(bytes,known,ch);
            if(!glyph) return false;
            result.writes.insert(result.writes.end(),glyph->writes.begin(),glyph->writes.end());
            put(0x178dc,glyph->next_cursor);
            return true;
        }
        AtariStartupTextCommandReceipt finish() {
            result.cursor=longword(0x178dc); result.line_start=longword(0x178e0);
            result.foreground=longword(0x178d4); result.background=longword(0x178d8);
            return std::move(result);
        }
        std::vector<std::uint8_t> bytes,known;
        AtariStartupTextCommandReceipt result{};
        unsigned glyph_count=0;
    };

public:
    [[nodiscard]] static std::optional<AtariStartupTextCommandReceipt> string(
        std::span<const std::uint8_t> ram,std::span<const std::uint8_t> owned,
        unsigned index,unsigned selection=1) {
        if (index>0x17f) return std::nullopt;
        auto context=begin(ram,owned);
        if(!context) return std::nullopt;
        auto& c=*context;
        if(!c.has(0x178e4,4) || c.longword(0x178e4)!=0x144cc
            || !c.matches(0x17b18,0x18,"49928151ba16d4d778fc25da6e56f22e55368e6631644cf00b2d2b34edacfd2a")
            || !c.matches(0x17968,0xec,"28432a945418f5a53975c8489df08da118c1cfff2f2cf5c89f7fdd4734750ccc")
            || !c.matches(0x17a68,0x44,"c4099f38e050b5af569f08c442f41f92449935d00a940ac4ba36fca8b3c25dc6")
            || !c.matches(0x17df2,0x18,"87f6568d4270e56cd6fd1e9487d5cd80fd10dfadd5dca5164575f2874133dfe9")
            || !table_matches(c,0x144cc,selection,false))
            return std::nullopt;
        auto source=c.relative(0x144cc,0x144cc+index*2U);
        if(!source) return std::nullopt;
        c.bytes[0x178f4]=0; c.known[0x178f4]=1;
        auto p=*source;
        std::vector<std::uint32_t> returns;
        const auto take=[&]() -> std::optional<std::uint8_t> {
            if(!c.has(p,1)) return std::nullopt;
            return c.bytes[p++];
        };
        for(unsigned steps=0;steps<1024;++steps) {
            const auto op=take();
            if(!op) return std::nullopt;
            if(*op==0) {
                if(returns.empty()) return c.finish();
                p=returns.back(); returns.pop_back();
                continue;
            }
            if(*op==0x10 || *op==0x11) {
                const auto color=take();
                if(!color) return std::nullopt;
                c.put(*op==0x10 ? 0x178d4 : 0x178d8,0x17854+(*color&15U)*8U);
            } else if(*op==0x16) {
                const auto x=take(), y=take();
                if(!x || !y || !c.has(0x16e40,4)) return std::nullopt;
                const bool scratch=c.bytes[0x178f6]!=0;
                if (scratch && (!c.has(0x178fc,4) || c.longword(0x178fc)!=224)) return std::nullopt;
                const auto at=scratch
                    ? std::uint64_t(0x69400U)+unsigned(*y)*896U+(*x/2U)*8U+(*x&1U)
                    : std::uint64_t(c.longword(0x16e40))
                        +std::min<unsigned>(*y,48)*640U+(*x/2U)*8U+(*x&1U);
                if(at>UINT32_MAX) return std::nullopt;
                c.put(0x178dc,at);
            } else if(*op==0x07) {
                c.put(0x178e0,c.longword(0x178dc));
            } else if(*op==0x08) {
                const auto at=std::uint64_t(c.longword(0x178e0))
                    +(c.bytes[0x178f6] ? 0x700U : 0x500U);
                if(at>UINT32_MAX) return std::nullopt;
                c.put(0x178dc,at); c.put(0x178e0,at);
            } else if(*op==0x1a) {
                const auto high=take(),low=take();
                if(!high || !low || *high || *low>=128 || returns.size()>=8) return std::nullopt;
                const auto nested=c.relative(0x144cc,0x144cc+2U*(*low));
                if(!nested) return std::nullopt;
                returns.push_back(p); p=*nested;
            } else if(*op==0x12) {
                const auto count=take(), ch=take();
                if(!count || !ch) return std::nullopt;
                const unsigned n=*count ? *count : 256U;
                for(unsigned i=0;i<n;++i) if(!c.glyph(*ch)) return std::nullopt;
            } else if(*op>=0x20 && (*op<0x80 || *op==0x81)) {
                if(!c.glyph(*op)) return std::nullopt;
            } else return std::nullopt;
        }
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<AtariStartupTextCommandReceipt> compressed(
        std::span<const std::uint8_t> ram,std::span<const std::uint8_t> owned,
        std::uint8_t index,unsigned selection=1) {
        auto context=begin(ram,owned);
        if(!context) return std::nullopt;
        auto& c=*context;
        if(c.bytes[0x178f4] || !c.matches(0x17ebe,0xc0,"a3ab4f28868c3bdc86a6bc2fa4c14a07f28875cb7d134c9e043d4f5577b4af4b")
            || !c.matches(0x17e94,0x20,"c78110568cf04fe18f72181b38ac7b44f56649de55125f84a2e56f5cfaec5560")
            || !table_matches(c,0x168cc,selection,true))
            return std::nullopt;
        const auto source=c.relative(0x168cc,0x168cc+index*2U);
        if(!source) return std::nullopt;
        auto p=*source;
        unsigned alphabet=0;
        bool upper=true;
        for(unsigned i=0;i<1024;++i) {
            if(!c.has(p+i/2U,1)) return std::nullopt;
            const auto byte=c.bytes[p+i/2U];
            const unsigned nibble=i&1U ? byte&15U : byte>>4U;
            if(!nibble) return c.finish();
            if(nibble==1) { alphabet^=1U; continue; }
            auto ch=c.bytes[0x17e94+alphabet*16U+nibble];
            if(upper && ch!=0x20) ch=static_cast<std::uint8_t>(ch-0x20);
            upper=ch==0x20;
            if(!c.glyph(ch)) return std::nullopt;
        }
        return std::nullopt;
    }

private:
    static bool table_matches(const Context& c,std::uint32_t at,unsigned selection,bool compressed) {
        constexpr const char* hashes[2][3]={
            {"962294ca51a4cc1f51de1d20d2e930e7794d47e557cf6be95dc0f3c5795b7e11",
             "d66c348107e517e70ad71df7800e8e2437acf536410a0829c6636a9ed9390555",
             "579b9e1ea34e64fdfe9d0859d812718a7fef411a8e49b0b48c4d6d1dfa869c44"},
            {"5c15e41bef412170d78527f4ab33d9b75b301e3c7d9e0ba531133a7729375a21",
             "713c159f2274d470763e20c93db9428aea99e07ef5d549905ed66ba34ce06718",
             "187a4845c9b01dd9f0ab135c825b0430854dd2426820be815c33bd8af42d18f5"}
        };
        return selection>=1 && selection<=3 && c.matches(at,0x200,hashes[compressed][selection-1]);
    }
    static std::optional<Context> begin(std::span<const std::uint8_t> ram,
        std::span<const std::uint8_t> owned) {
        if(ram.size()>0x100000 || owned.size()<ram.size()) return std::nullopt;
        Context c(ram,owned);
        if(!c.has(0x178d4,16) || !c.has(0x178f4,1) || !c.has(0x178f6,1)
            || c.bytes[0x178f6]>1)
            return std::nullopt;
        return c;
    }
};

} // namespace eon
