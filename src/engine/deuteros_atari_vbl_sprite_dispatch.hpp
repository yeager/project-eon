#pragma once

#include "data/sha256.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct AtariVblSpriteCall {
    std::uint16_t d0_low,d1_low,d2_low;
    std::uint32_t a0,return_pc;
};
struct AtariVblSpriteDispatchReceipt {
    std::uint32_t stop_before_address;
    std::uint8_t counter_18886;
    std::optional<AtariVblSpriteCall> sprite;
};

// $188fa..$18952. Only the counter and optional source sprite-call
// arguments are projected. The caller must execute the sprite service
// before continuing from $18952 when a call is returned.
class AtariVblSpriteDispatchProjection {
public:
    [[nodiscard]] static std::optional<AtariVblSpriteDispatchReceipt> project(
        std::uint32_t entry_pc,std::span<const std::uint8_t> ram,
        std::span<const std::uint8_t> owned) {
        const auto has=[&](std::uint32_t a,std::size_t n) {
            return a<=ram.size() && n<=ram.size()-a && a<=owned.size() && n<=owned.size()-a
                && std::all_of(owned.begin()+a,owned.begin()+a+n,[](auto b){return b!=0;});
        };
        if(entry_pc!=0x188fa || !has(0x188fa,0x58) || !has(0x18886,1)
            || to_hex(sha256(ram.subspan(0x188fa,0x58)))!=
                "8d2fc5c28d2a3dfb8fb8b54fce3e06f3283c1d5285828ffe98aa06e8cf160813")
            return std::nullopt;
        const auto word=[&](std::uint32_t a) {
            return static_cast<unsigned>((ram[a]<<8U)|ram[a+1]);
        };
        const auto counter=static_cast<std::uint8_t>(ram[0x18886]+1U);
        const auto phase=counter&7U;
        AtariVblSpriteDispatchReceipt result{0x18952,counter,{}};
        unsigned mode=0;
        if(phase==0) {
            if(!has(0x18888,2)) return std::nullopt;
            mode=word(0x18888);
        } else if(phase==4) {
            if(!has(0x14396,1)) return std::nullopt;
            if(ram[0x14396]) mode=10;
        }
        if(!mode) return result;
        // SUBQ.B affects the low byte only. Bound the observed sprite table.
        const auto index=(mode&0xff00U)|((mode-1U)&0xffU);
        if(index>15) return std::nullopt;
        const auto table=0x18b6aU+index*4U+2U;
        if(!has(table,2)) return std::nullopt;
        const auto d2=index*9U;
        result.stop_before_address=0x1894c;
        result.sprite=AtariVblSpriteCall{
            static_cast<std::uint16_t>(((counter&63U)>>3U)+d2),
            static_cast<std::uint16_t>(word(table)),static_cast<std::uint16_t>(d2),
            0x18b6a,0x18952};
        return result;
    }
};

} // namespace eon
