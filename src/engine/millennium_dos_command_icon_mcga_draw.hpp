#pragma once

#include "engine/millennium_dos_command_icon_conversion.hpp"
#include "data/millennium_dos_video_driver.hpp"

namespace eon {

// Function $1b, MCGA $1032..$10b4. The source is column-major.
// Only the non-wrapping, visible rectangle and the owned $a000 mapping
// are admitted. The transparent byte is read from the actual descriptor.
[[nodiscard]] inline MillenniumDosCommandIconConversion
draw_millennium_dos_command_icon_mcga(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& s,
    const MillenniumDosPostGxRecordRenderCheckpoint& render, const NativeRuntimeMemory& memory) {
    MillenniumDosCommandIconConversion out;
    out.error = "Command MCGA blit requires its owned sprite, driver and visible rectangle";
    if (!s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || s.cx != 0x6faa || s.command_icon_phase != 5
        || s.next_instruction != 0x5b82 || s.next_target != 0x124 || s.ax != 0x1b || s.remaining
        || !render.mcga || !render.eon_owned || render.original_execution_observed
        || render.energy_direct || render.base_direct || render.generation != s.generation
        || render.game_segment != s.game_segment || !render.decoded_segment
        || !driver_segment || !millennium_dos_command_icon_code_owned(game, memory, s.game_segment)
        || driver.size() != 4366 || to_hex(sha256(driver))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228") return out;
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
    for (const auto& [start,count] : {std::pair{0x5b82U,0x13U}, {0x124U,13U}, {0xae84U,5U}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    for (const auto& [start,count] : {std::pair{0x66U,2U}, {0x666U,0x1bU}, {0x1032U,0x83U}})
        for (unsigned i=0;i<count;++i)
            if (byte(driver_segment,start+i)!=driver[start+i]) return out;
    if (word(driver_segment,0x68)!=0x1032 || word(0,0x244)!=0 || word(0,0x246)!=driver_segment
        || word(driver_segment,0x80)!=0 || word(driver_segment,0x82)!=0xa000
        || byte(cs,0xda05)!=1 || byte(cs,0x4368)!=1 || byte(cs,0x55ae)!=1
        || word(cs,0x4109)!=1 || word(cs,0x55ac)!=1
        || word(cs,0x4354)!=0x4348 || word(cs,0x4356)!=cs
        || word(cs,0x4348)!=render.width || word(cs,0x434a)!=render.height
        || word(cs,0x434c)!=0 || word(cs,0x434e)!=render.decoded_segment
        || word(cs,0x435e)!=0 || word(cs,0x4360)!=0
        || word(cs,0x4362)!=render.width || word(cs,0x4364)!=render.height) return out;
    const auto key=byte(cs,0x4350), mapping=byte(cs,0x4358), count=byte(driver_segment,0xac);
    const auto x=word(cs,0x435c), y=word(cs,0x435a);
    if (!key || !mapping || !count || *mapping!=0 || *mapping>=*count || !x || !y
        || *x>=320 || *y>=200 || !render.width || !render.height
        || render.width>200U-*y || static_cast<unsigned>(render.width)*render.height>65535U)
        return out;
    const auto width=std::min<unsigned>(render.height,320U-*x);
    out.effects={"millennium-command-mcga-blit-"+std::to_string(s.generation)
        +"-"+std::to_string(memory.revision()),true,{}};
    const auto put=[&](NativeRuntimeLocation at, MemoryTransferElementWidth size, unsigned value) {
        out.effects.effects.push_back({out.effects.effects.size()+1U,at,size,
            NativeRuntimeByteOrder::little_endian,value});
    };
    if(width!=render.height)
        put({NativeRuntimeAddressSpace::dos_segmented,cs,0x4364},MemoryTransferElementWidth::word,width);
    for(unsigned row=0;row<render.width;++row) for(unsigned col=0;col<width;++col) {
        const auto pixel=byte(render.decoded_segment,row*render.height+col);
        if(!pixel) { out.effects.effects.clear(); return out; }
        if(*pixel==*key) continue;
        const auto offset=(*y+row)*320U+*x+col;
        put({NativeRuntimeAddressSpace::dos_segmented,0xa000,offset},MemoryTransferElementWidth::byte,*pixel);
        put({NativeRuntimeAddressSpace::linear,std::nullopt,0xa0000U+offset},MemoryTransferElementWidth::byte,*pixel);
    }
    // $5b85..$5b94 takes the unchanged-mode return; $5b18 clears the flag.
    put({NativeRuntimeAddressSpace::dos_segmented,cs,0x55ae},MemoryTransferElementWidth::byte,0);
    out.checkpoint=s;
    out.checkpoint.command_icon_phase=6;
    out.checkpoint.next_instruction=0xae87;
    out.checkpoint.next_target=0xae28;
    out.accepted=true;
    out.error.clear();
    return out;
}

} // namespace eon
