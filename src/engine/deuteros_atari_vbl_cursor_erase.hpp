#pragma once

#include "data/sha256.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct AtariVblCursorWrite { std::uint32_t address; std::uint8_t value; };
struct AtariVblCursorEraseReceipt {
    std::uint32_t stop_before_address;
    std::vector<AtariVblCursorWrite> writes;
};

// $185da and $1865a only. The caller establishes the preceding VBL
// prefix and invokes this at $185da. A receipt ends before RTS and
// does not certify the surrounding interrupt or its stack.
class AtariVblCursorEraseProjection {
public:
    [[nodiscard]] static std::optional<AtariVblCursorEraseReceipt> project(
        std::uint32_t entry_pc,std::span<const std::uint8_t> ram,
        std::span<const std::uint8_t> owned) {
        const auto has=[&](std::uint32_t a,std::size_t n) {
            return a<=ram.size() && n<=ram.size()-a && a<=owned.size() && n<=owned.size()-a
                && std::all_of(owned.begin()+a,owned.begin()+a+n,[](auto x){return x!=0;});
        };
        const auto matches=[&](std::uint32_t a,std::size_t n,const char* hash) {
            return has(a,n) && to_hex(sha256(ram.subspan(a,n)))==hash;
        };
        if(entry_pc!=0x185da
            || !matches(0x185da,0x26,"a105053ad51c76d995d28bb71cc5dd98d3fd4cf32092d401573d8bc377c26591")
            || !has(0x17fd4,1)) return std::nullopt;
        AtariVblCursorEraseReceipt result{0x185fe,{}};
        if(ram[0x17fd4]) { result.stop_before_address=0x185e2; return result; }
        if(!has(0x17fd3,1)) return std::nullopt;
        if(!ram[0x17fd3]) return result;
        if(!matches(0x1865a,0x3c,"95cadc94cdac0652ac0313c7bf76546b7b0a7656ad4d96d3e07c18fb3f9454ef")
            || !has(0x18600,4) || !has(0x2c056,4) || !has(0x183f8,256)) return std::nullopt;
        const auto word=[&](std::uint32_t a) {
            return static_cast<unsigned>((ram[a]<<8U)|ram[a+1]);
        };
        const auto base=(static_cast<std::uint32_t>(word(0x2c056))<<16U)|word(0x2c058);
        // The source uses ADD.W and ADDA.W here. Bound the resulting
        // signed displacement to the admitted startup screen.
        const auto offset=static_cast<std::uint16_t>(((word(0x18600)&0xfff0U)>>1U)
            +word(0x18602)*160U);
        if(base!=0x71100 || offset>=0x8000 || offset+15U*160U+16U>32000U
            || base>ram.size() || 32000U>ram.size()-base) return std::nullopt;
        result.stop_before_address=0x18694;
        result.writes.push_back({0x17fd3,0});
        for(unsigned row=0;row<16;++row)
            for(unsigned byte=0;byte<16;++byte)
                result.writes.push_back({base+offset+row*160U+byte,ram[0x183f8+row*16U+byte]});
        return result;
    }
};

} // namespace eon
