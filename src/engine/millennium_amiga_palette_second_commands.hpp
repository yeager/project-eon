#pragma once

#include "engine/millennium_amiga_palette_busy_prefix.hpp"
#include "engine/millennium_amiga_palette_control_prefix.hpp"

#include <array>

namespace eon {

struct MillenniumAmigaPaletteSecondCommands {
    std::uint32_t count_slot=0,clear_slot=0,channel_slot=0,channel_state=0,source_after=0;
    std::uint8_t first_value=0,second_value=0;
};

// Channel 1's busy return, channel index and indexed $4991a command.
// The next command at $49662 remains pending.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteSecondCommands>
millennium_amiga_palette_second_commands(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t source,std::uint8_t busy,std::uint16_t count,
    std::span<const std::uint8_t> commands) {
    if (entry!=0x495e0 || source!=0x49cdb || commands.size()!=4
        || !millennium_amiga_palette_busy_prefix(stage,entry,busy,count)
        || !millennium_amiga_palette_control_prefix(stage,0x497f6,commands[0])
        || to_hex(sha256(stage.subspan(0x891a,0x14)))!=
            "238104c5aa33b1a7bcd9842137d5aed8977166308d6636ac5e3ebb30677bc211")
        return std::nullopt;
    for (unsigned i=0;i<commands.size();++i)
        if (commands[i]!=stage[source-0x41000U+i]) return std::nullopt;
    if (commands[1]!=0x86 || commands[2]!=1 || commands[3]!=2) return std::nullopt;
    const auto at=0x49968U+((commands[1]*2U)&0xffU)-0x41000U;
    const auto target=0x49408U+((std::uint32_t(stage[at])<<8U)|stage[at+1]);
    if (target!=0x4991a) return std::nullopt;
    return MillenniumAmigaPaletteSecondCommands{0x499e2,0x499c4,0x499dc,0x49b4e,
        source+4,commands[2],commands[3]};
}

} // namespace eon
