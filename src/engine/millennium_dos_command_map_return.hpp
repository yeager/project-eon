#pragma once

#include "engine/millennium_dos_command_icon_conversion.hpp"

namespace eon {

// $ae87 tail-calls the mouse bounds at $ae28. The owned $af6e
// caller resumes at $af71, copies the selected hit records and calls
// the first enabled icon at $afba. Restrict this path to type 1.
[[nodiscard]] inline MillenniumDosCommandIconConversion
advance_millennium_dos_command_map_return(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& s, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconConversion out;
    out.error = "Command map return requires its owned type-one object and caller";
    if (!s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || s.cx != 0x6faa || s.command_icon_phase != 6
        || s.next_instruction != 0xae87 || s.next_target != 0xae28 || s.remaining
        || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment)) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(seg,at), hi=byte(seg,at+1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs=s.game_segment;
    for (const auto& [start,count] : {std::pair{0xae28U,0x12U}, {0x0b1bU,0x20U},
             {0xaf6eU,0x59U}, {0xadacU,9U}, {0xade5U,0x40U}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    const auto pool=word(cs,0x0114), object=word(cs,0xda2a);
    if (word(cs,0x0112)!=4 || !pool || !*pool || !object || *object!=s.command_icon_object
        || *object<4 || (*object-4U)%0x50U || (*object-4U)/0x50U>=32
        || byte(*pool,*object)!=1 || byte(cs,0x55ae)!=0 || byte(cs,0x07d8)!=0
        || byte(cs,0xadad)!=7) return out;
    out.effects={"millennium-command-map-return-"+std::to_string(s.generation)
        +"-"+std::to_string(memory.revision()),true,{}};
    const auto put=[&](unsigned at, MemoryTransferElementWidth width, unsigned value) {
        out.effects.effects.push_back({out.effects.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,cs,at},width,
            NativeRuntimeByteOrder::little_endian,value});
    };
    using W=MemoryTransferElementWidth;
    for(const auto& [at,value]:{std::pair{0x07e2U,0U},{0x07e4U,0x26eU},{0x07e6U,0x88U},{0x07e8U,0xbcU}})
        put(at,W::word,value);
    // $af93..$afa5 copies the three selected eight-byte records.
    for(unsigned i=0;i<24;++i) put(0xadb5U+i,W::byte,game[0xade5U-0x100U+i]);
    put(0x75a8,W::byte,3);
    put(0x75a6,W::word,0xadb5);
    out.checkpoint=s;
    out.checkpoint.command_icon_phase=7;
    out.checkpoint.next_instruction=0xafbd;
    out.checkpoint.next_target=0x5b1f;
    out.checkpoint.ax=0x74;
    out.accepted=true;
    out.error.clear();
    return out;
}

} // namespace eon
