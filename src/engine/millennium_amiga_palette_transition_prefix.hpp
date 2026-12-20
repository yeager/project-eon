#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteTransitionPrefix {
    std::array<std::uint8_t,96> working_bytes{};
    std::array<std::uint16_t,16> rgb4{};
    std::uint32_t saved_a3=0, saved_a3_address=0, caller_return_address=0;
    std::uint32_t a0=0,a1=0,a4=0,a5=0,a6=0,call=0,return_address=0;
    std::uint16_t d0_word=0,d4_word=0,d5_word=0,d6_word=0,d7_word=0;
    std::int16_t graphics_vector=0;
};

// Only the first local pass of the $42390 caller is modeled. The pending
// graphics.library call has no assumed return or visible display effect.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteTransitionPrefix>
millennium_amiga_palette_transition_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t unpack_return, std::uint32_t a3, std::uint32_t a4,
    std::uint32_t entry_sp, std::uint32_t stack_return, std::uint32_t graphics_base) {
    if (unpack_return!=0x41acc || a3!=0x41f50 || a4!=0x41f70
        || entry_sp<8 || entry_sp>0xfffff8 || (entry_sp&1U) || stack_return!=0x42592
        || graphics_base<=0xc0 || graphics_base>0xffffff || (graphics_base&1U)
        || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x1580,0x40)))!="6dea50d1272e30146d6464a396d26f97845545efc5bdb9b4144a5b35686e1b15"
        || to_hex(sha256(stage.subspan(0x1390,0xa4)))!="b554b1aa8866b32ef765bf15121f5af331f578f7cbb7687d26ad6ef7e59888d4"
        || to_hex(sha256(stage.subspan(0xf70,96)))!="a2263d35c251e787a9a5705a5277bcf641321817f825e7689081280fbd157dfe")
        return std::nullopt;
    MillenniumAmigaPaletteTransitionPrefix result;
    for (std::size_t i=0;i<96;++i) result.working_bytes[i]=stage[0xf70+i];
    // The local scratch words start cleared. D4 is reset for each entry.
    for (std::size_t color=0;color<16;++color) {
        std::uint16_t value=0;
        std::uint16_t step=0x100;
        for (std::size_t component=0;component<3;++component) {
            const auto offset=color*6+component*2;
            const auto sum=unsigned(result.working_bytes[offset])+result.working_bytes[offset+1];
            if (sum>0xffU) value=static_cast<std::uint16_t>(value+step);
            result.working_bytes[offset]=static_cast<std::uint8_t>(sum);
            step=static_cast<std::uint16_t>(step>>4U);
        }
        result.rgb4[color]=value;
    }
    result.saved_a3=a3; result.saved_a3_address=entry_sp-4;
    result.caller_return_address=stack_return;
    result.a0=0x418a4; result.a1=0x42370; result.a4=0x42370;
    result.a5=0x42390; result.a6=graphics_base;
    result.call=0x42408; result.return_address=0x4240c;
    result.d0_word=16; result.d4_word=0; result.d5_word=0xffff;
    result.d6_word=0xffff; result.d7_word=14; result.graphics_vector=-0xc0;
    return result;
}

} // namespace eon
