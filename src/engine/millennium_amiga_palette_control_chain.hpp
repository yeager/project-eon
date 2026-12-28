#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteControlChain {
    std::uint32_t channel_table=0,dispatch_target=0,source_after=0;
    std::uint16_t period=0;
    std::uint8_t channel_attribute=0;
};

// Two control commands return to $49662. The third command reaches
// the indexed JMP without executing its destination.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteControlChain>
millennium_amiga_palette_control_chain(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t source,std::span<const std::uint8_t> commands,
    std::uint16_t mode) {
    if (entry!=0x497f6 || source!=0x49b8e || commands.size()!=3 || mode!=10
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
    // Restrict the admitted stream to the observed two controls and
    // the following indexed dispatch. Other branches remain pending.
    const auto first=byte(source-1);
    if (first!=0xa1 || commands[0]!=0xe5 || commands[1]!=0x82 || commands[2]!=0xe2)
        return std::nullopt;
    const auto table_offset=word(0x49f82U+(first-0xa0U)*2U);
    const auto jump_offset=word(0x49968U+((commands[1]*2U)&0xffU));
    if (table_offset&0x8000U || jump_offset&0x8000U || !table_offset) return std::nullopt;
    const auto table=0x49408U+table_offset;
    const auto period=(commands[0]-0xdfU)*mode;
    if (period>0xffffU) return std::nullopt;
    return MillenniumAmigaPaletteControlChain{table,0x49408U+jump_offset,source+2,
        static_cast<std::uint16_t>(period),byte(table-1)};
}

} // namespace eon
