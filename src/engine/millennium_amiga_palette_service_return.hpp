#pragma once

#include "engine/millennium_amiga_palette_transition_prefix.hpp"

namespace eon {

// Eon's LoadRGB4 service is void. This continuation models only the
// caller's delay and DBRA, then the next local palette pass. It leaves the
// next service pending and does not publish a viewport.
struct MillenniumAmigaPaletteServiceReturn {
    std::array<std::uint8_t,96> working_bytes{};
    std::array<std::uint16_t,16> rgb4{};
    std::uint32_t call=0,return_address=0,a0=0,a1=0,a4=0,a5=0,a6=0;
    std::uint16_t d0_word=0,d4_word=0,d5_word=0,d6_word=0,d7_word=0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaPaletteServiceReturn>
millennium_amiga_palette_service_return(std::span<const std::uint8_t> stage,
    const MillenniumAmigaPaletteTransitionPrefix& previous,
    std::span<const std::uint8_t> owned_working,
    std::span<const std::uint16_t> owned_palette,
    bool eon_load_rgb4_returned) {
    if (!eon_load_rgb4_returned || owned_working.size()!=96 || owned_palette.size()!=16)
        return std::nullopt;
    const auto verified=millennium_amiga_palette_transition_prefix(stage,0x41acc,0x41f50,0x41f70,
        previous.saved_a3_address+4,previous.caller_return_address,previous.a6);
    if (!verified || previous.call!=0x42408 || previous.return_address!=0x4240c
        || previous.a0!=0x418a4 || previous.a1!=0x42370 || previous.a4!=0x42370
        || previous.a5!=0x42390 || previous.d0_word!=16 || previous.d4_word!=0
        || previous.d5_word!=0xffff || previous.d6_word!=0xffff || previous.d7_word!=14
        || previous.working_bytes!=verified->working_bytes || previous.rgb4!=verified->rgb4
        || !std::equal(owned_working.begin(),owned_working.end(),previous.working_bytes.begin())
        || !std::equal(owned_palette.begin(),owned_palette.end(),previous.rgb4.begin()))
        return std::nullopt;
    MillenniumAmigaPaletteServiceReturn result;
    result.working_bytes=previous.working_bytes;
    result.rgb4=previous.rgb4;
    for (std::size_t color=0;color<16;++color) {
        std::uint16_t step=0x100,value=result.rgb4[color];
        for (std::size_t component=0;component<3;++component) {
            const auto offset=color*6+component*2;
            const auto sum=unsigned(result.working_bytes[offset])+result.working_bytes[offset+1];
            if (sum>0xffU) value=static_cast<std::uint16_t>(value+step);
            result.working_bytes[offset]=static_cast<std::uint8_t>(sum);
            step=static_cast<std::uint16_t>(step>>4U);
        }
        result.rgb4[color]=value;
    }
    result.call=0x42408; result.return_address=0x4240c;
    result.a0=0x418a4; result.a1=0x42370; result.a4=0x42370; result.a5=0x42390;
    result.a6=previous.a6; result.d0_word=16; result.d4_word=0;
    result.d5_word=0xffff; result.d6_word=0xffff; result.d7_word=13;
    return result;
}

} // namespace eon
