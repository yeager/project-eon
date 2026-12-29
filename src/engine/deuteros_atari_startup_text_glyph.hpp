#pragma once

#include "data/sha256.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct AtariStartupTextByteWrite {
    std::uint32_t address;
    std::uint8_t value;
};

struct AtariStartupTextGlyphReceipt {
    std::array<AtariStartupTextByteWrite,32> writes;
    std::uint32_t next_cursor;
};

// Only the opaque, single-height $17ba0/$17baa glyph path. The caller
// supplies both bytes and their ownership map. Parsing $17b18 strings,
// changing colors, and committing the cursor are separate source services.
class AtariStartupTextGlyphProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupTextGlyphReceipt> project(
        std::span<const std::uint8_t> ram, std::span<const std::uint8_t> owned,
        std::uint8_t character) {
        const auto has=[&](std::uint32_t at,std::size_t n) {
            return at<=ram.size() && n<=ram.size()-at && at<=owned.size()
                && n<=owned.size()-at
                && std::all_of(owned.begin()+at,owned.begin()+at+n,
                    [](std::uint8_t v){return v!=0;});
        };
        const auto matches=[&](std::uint32_t at,std::size_t n,const char* hash) {
            return has(at,n) && to_hex(sha256(ram.subspan(at,n)))==hash;
        };
        const auto word=[&](std::uint32_t at) {
            return (std::uint32_t(ram[at])<<8U)|ram[at+1];
        };
        const auto longword=[&](std::uint32_t at) {
            return (word(at)<<16U)|word(at+2);
        };
        if (character<0x20 || (character>=0x80 && character!=0x81) || !has(0x16e40,4)
            || (character==0x81 && !matches(0x176de,8,
                "f5a132d21ff9dccb14b95da887671ed639505c638f17681964410b894ce4d85a"))
            || !has(0x178d4,12) || !has(0x178f4,1) || !has(0x178f6,1) || !has(0x17904,8)
            || !matches(0x17b64,0x46,"fc2b20d987358c2a4fde84835327aea241bc2785e22704241cec31f6c99b25d9")
            || !matches(0x17ba0,0x92,"ce7b8130094465d86ac10f22355218b4d178434a71b77390b4ad9b3ab8bfc590")
            || !matches(0x173d6,0x300,"97c9f0ceaa5f01ee3fe922f3ab3e628b791600f1338f9da8e1d45fb99b8d6297")
            || !matches(0x17854,0x80,"b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
            || ram[0x178f4] || ram[0x178f6]>1 || longword(0x17904)!=0x173d6
            || longword(0x17908)!=1) return std::nullopt;
        const auto screen=longword(0x16e40), fg=longword(0x178d4);
        const auto bg=longword(0x178d8), cursor=longword(0x178dc);
        const auto color=[](std::uint32_t p) {
            return p>=0x17854 && p<0x178d4 && (p-0x17854)%8==0;
        };
        const auto target=ram[0x178f6] ? 0x69400U : screen;
        const unsigned stride=ram[0x178f6] ? 224U : 160U;
        if (ram[0x178f6] && (!has(0x178fc,4) || longword(0x178fc)!=stride))
            return std::nullopt;
        if (!color(fg) || !color(bg) || target>ram.size() || 32000>ram.size()-target
            || cursor<target || cursor-target>=32000
            || cursor-target+7*stride+6>=32000) return std::nullopt;
        AtariStartupTextGlyphReceipt result{};
        const auto glyph=0x173d6U+(character-0x20U)*8U;
        unsigned n=0;
        for(unsigned row=0;row<8;++row) {
            const auto mask=ram[glyph+row];
            for(unsigned plane=0;plane<4;++plane) {
                const auto f=ram[fg+plane*2+1], b=ram[bg+plane*2+1];
                result.writes[n++]={cursor+row*stride+plane*2,
                    static_cast<std::uint8_t>((f&mask)|(b&~mask))};
            }
        }
        result.next_cursor=cursor+(cursor&1U ? 7U : 1U);
        return result;
    }
};

} // namespace eon
