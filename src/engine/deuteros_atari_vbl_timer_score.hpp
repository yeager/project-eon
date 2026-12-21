#pragma once

#include "data/sha256.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct AtariVblTimerWrite {
    std::uint32_t address;
    std::uint8_t value;
};

struct AtariVblTimerReceipt {
    std::uint32_t stop_before_address;
    std::vector<AtariVblTimerWrite> writes;
};

// Only $18962..$18a16. The caller must establish the preceding VBL
// services and the exact entry PC. This does not complete the interrupt.
// The supplied ownership map is authoritative for every source read.
class AtariVblTimerScoreProjection {
public:
    [[nodiscard]] static std::optional<AtariVblTimerReceipt> project(
        std::uint32_t entry_pc, std::span<const std::uint8_t> ram,
        std::span<const std::uint8_t> owned) {
        constexpr std::size_t end=0x18a16;
        if (entry_pc!=0x18962 || ram.size()<end || owned.size()<end) return std::nullopt;
        auto bytes=std::vector<std::uint8_t>(ram.begin(),ram.begin()+end);
        auto valid=std::vector<std::uint8_t>(owned.begin(),owned.begin()+end);
        const auto read=[&](std::uint32_t a,unsigned n)->std::optional<std::uint32_t> {
            if(a>end || n>end-a || !std::all_of(valid.begin()+a,valid.begin()+a+n,
                    [](auto v){return v!=0;})) return std::nullopt;
            std::uint32_t v=0;
            for(unsigned i=0;i<n;++i) v=(v<<8U)|bytes[a+i];
            return v;
        };
        const auto code=std::span(bytes).subspan(0x18962,0xb4);
        if(!std::all_of(valid.begin()+0x18962,valid.begin()+end,[](auto v){return v!=0;})
            || to_hex(sha256(code))!="0c4400826d80c1a0a0410a56d46c5cea845bcf15298f3097ef44d5b9382a91b8")
            return std::nullopt;
        AtariVblTimerReceipt result{0x18a16,{}};
        const auto write=[&](std::uint32_t a,std::uint32_t value,unsigned n) {
            for(unsigned i=0;i<n;++i) {
                const auto b=static_cast<std::uint8_t>(value>>((n-i-1)*8U));
                bytes[a+i]=b; valid[a+i]=1;
                result.writes.push_back({a+i,b});
            }
        };
        const auto pause=read(0x18892,1);
        if(!pause) return std::nullopt;
        if(!*pause) {
            const auto time=read(0x170f6,4), sub=read(0xb788,2);
            if(!time || !sub) return std::nullopt;
            write(0x170f6,*time+4U,4);
            auto next=static_cast<std::uint16_t>(*sub+4U);
            if(next>=200) {
                const auto seconds=read(0xb78a,4);
                if(!seconds) return std::nullopt;
                next=static_cast<std::uint16_t>(next-200U);
                write(0xb78a,*seconds+1U,4); write(0x1885c,1,1);
            }
            write(0xb788,next,2);
        }
        const auto halt=read(0x1885d,1);
        if(!halt) return std::nullopt;
        if(*halt) return result;
        const auto last=read(0x18844,4);
        if(!last) return std::nullopt;
        const auto current=static_cast<std::uint32_t>(*last+4U);
        write(0x18844,current,4);
        if(current<*last) return result;
        const auto rem=read(0x18848,2), limit=read(0x1884a,2);
        if(!rem || !limit) return std::nullopt;
        auto elapsed=static_cast<std::uint16_t>(*rem+4U);
        if(elapsed>=*limit) {
            write(0x1885d,1,1);
            elapsed=static_cast<std::uint16_t>(elapsed-*limit);
            const auto amount=read(0x1884c,4);
            if(!amount) return std::nullopt;
            for(unsigned i=0;i<25;++i) {
                const auto at=0xb792U+i*4U;
                const auto old=read(at,4);
                if(!old) return std::nullopt;
                write(at,*old+*amount,4);
            }
            const auto score=read(0xb78e,4), fraction=read(0x1888e,2);
            if(!score || !fraction) return std::nullopt;
            write(0xb78e,*score+*amount,4);
            auto f=static_cast<std::uint16_t>(*fraction+*amount);
            if(f>=10000) { write(0x1885e,1,1); f=static_cast<std::uint16_t>(f-10000U); }
            write(0x1888e,f,2);
        }
        write(0x18848,elapsed,2);
        return result;
    }
};

} // namespace eon
