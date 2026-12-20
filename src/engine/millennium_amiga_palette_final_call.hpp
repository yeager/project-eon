#pragma once

#include "engine/millennium_amiga_palette_service_return.hpp"

namespace eon {

// The remaining DBRA passes use the same local carry operations. Each
// LoadRGB4 must have returned under the explicit Eon void-service policy.
struct MillenniumAmigaPaletteFinalCall {
    std::array<std::uint8_t,96> working_bytes{};
    std::array<std::uint16_t,16> rgb4{};
    std::uint32_t call=0,return_address=0,a0=0,a1=0,a6=0;
    std::uint16_t d0_word=0,d4_word=0,d5_word=0,d6_word=0,d7_word=0;
    std::uint32_t completed_loop_calls=0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaPaletteFinalCall>
millennium_amiga_palette_final_call(std::span<const std::uint8_t> stage,
    const MillenniumAmigaPaletteTransitionPrefix& first,
    const MillenniumAmigaPaletteServiceReturn& second,
    std::span<const std::uint8_t> owned_working,
    std::span<const std::uint16_t> owned_palette,
    bool eon_remaining_load_rgb4_returns) {
    if (!eon_remaining_load_rgb4_returns || owned_working.size()!=96 || owned_palette.size()!=16)
        return std::nullopt;
    const auto verified=millennium_amiga_palette_service_return(stage,first,
        first.working_bytes,first.rgb4,true);
    if (!verified || second.call!=verified->call || second.return_address!=verified->return_address
        || second.a0!=verified->a0 || second.a1!=verified->a1 || second.a4!=verified->a4
        || second.a5!=verified->a5 || second.a6!=verified->a6
        || second.d0_word!=verified->d0_word || second.d4_word!=verified->d4_word
        || second.d5_word!=verified->d5_word || second.d6_word!=verified->d6_word
        || second.d7_word!=verified->d7_word || second.working_bytes!=verified->working_bytes
        || second.rgb4!=verified->rgb4
        || !std::equal(owned_working.begin(),owned_working.end(),second.working_bytes.begin())
        || !std::equal(owned_palette.begin(),owned_palette.end(),second.rgb4.begin()))
        return std::nullopt;
    MillenniumAmigaPaletteFinalCall result;
    result.working_bytes=second.working_bytes;
    result.rgb4=second.rgb4;
    // The pending second call is included in the 14 remaining loop calls.
    // DBRA branches from 13 down to 0, then falls through with $ffff.
    result.completed_loop_calls=2;
    for (unsigned pass=0;pass<13;++pass) {
        for (std::size_t color=0;color<16;++color) {
            std::uint16_t value=result.rgb4[color],step=0x100;
            for (std::size_t component=0;component<3;++component) {
                const auto offset=color*6+component*2;
                const auto sum=unsigned(result.working_bytes[offset])+result.working_bytes[offset+1];
                if (sum>0xffU) value=static_cast<std::uint16_t>(value+step);
                result.working_bytes[offset]=static_cast<std::uint8_t>(sum);
                step=static_cast<std::uint16_t>(step>>4U);
            }
            result.rgb4[color]=value;
        }
        ++result.completed_loop_calls;
    }
    // $4241a restores A3 into A1 before the final call at $4242e.
    result.call=0x4242e; result.return_address=0x42432;
    result.a0=0x418a4; result.a1=first.saved_a3; result.a6=first.a6;
    result.d0_word=16; result.d4_word=0; result.d5_word=0xffff;
    result.d6_word=0xffff; result.d7_word=0xffff;
    return result;
}

} // namespace eon
