#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteSecondDispatch {
    std::uint32_t channel_table=0,source_after=0,next_instruction=0;
    std::uint16_t period=0;
    std::uint8_t command=0;
};

// Two control commands return to the decoder. A positive command then
// falls through to the sample-data path without executing its stores.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteSecondDispatch>
millennium_amiga_palette_second_dispatch(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t source,std::span<const std::uint8_t> commands,std::uint16_t mode) {
    if (entry!=0x49662 || source!=0x49cdf || commands.size()!=3 || mode!=10
        || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x87f6,0x86)))!=
            "b3201466de60783871d64daf095f3d857c4dcd6db1eac94a82e010b89a681b49")
        return std::nullopt;
    const auto byte=[&](std::uint32_t address) { return stage[address-0x41000U]; };
    const auto word=[&](std::uint32_t address) {
        return static_cast<std::uint16_t>((std::uint16_t(byte(address))<<8U)|byte(address+1));
    };
    for (unsigned i=0;i<3;++i) if (commands[i]!=byte(source+i)) return std::nullopt;
    if (commands[0]!=0xa9 || commands[1]!=0xf7 || commands[2]!=0x21) return std::nullopt;
    const auto offset=word(0x49f82U+(commands[0]-0xa0U)*2U);
    if (offset&0x8000U) return std::nullopt;
    const auto period=(commands[1]-0xdfU)*mode;
    if (period>0xffffU) return std::nullopt;
    return MillenniumAmigaPaletteSecondDispatch{0x49408U+offset,source+3,0x4966a,
        static_cast<std::uint16_t>(period),commands[2]};
}

} // namespace eon
