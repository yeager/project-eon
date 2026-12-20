#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaGraphicsUnpackPrefix {
    std::uint32_t a3=0, a4=0, a5=0, a6=0, a0=0;
    std::uint32_t d6_word=0, d7_word=0, d5_word=0, d2_word=0;
    std::uint32_t next_instruction=0;
};

// Local setup only. The first stream byte and its branch are still pending.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackPrefix>
millennium_amiga_graphics_unpack_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a4, std::uint32_t a5,
    std::uint16_t d6, std::uint16_t d7) {
    if (entry!=0x41994 || a4!=0x42694 || a5==0 || a5>0xffffff || (a5&1U)
        || d6!=0x50 || (d7&0xffU)!=0xc8 || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x994,0x24)))!="35b718a94425957f43597005413ab24e27b4291cd9d7e9d3b697f2d59602c3a0"
        || to_hex(sha256(stage.subspan(0x157a,6)))!="aadbe0be88160ba9308f8085cfaac6e274ba122a6bc32ad2785fa7551de16bdf")
        return std::nullopt;
    return MillenniumAmigaGraphicsUnpackPrefix{0x41990,a4,a5,a5,a5,
        ((std::uint32_t(d6)-1U)>>2U)+1U,d7&0xffU,4,0,0x419b4};
}

} // namespace eon
