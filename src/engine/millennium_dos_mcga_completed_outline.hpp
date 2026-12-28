#pragma once

#include "engine/millennium_dos_research_panel_mcga_outline.hpp"
#include "engine/millennium_dos_completed_outline_prefix.hpp"
#include <map>

namespace eon {

// $9d22 calls $4d2c with row $11. The MCGA $4b70 path saves the
// linear aperture before $4d33; the saved allocation is owned by the caller.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch>
save_millennium_dos_mcga_completed_screen(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0x9d22 || prior.next_target != 0x4d2c
        || !vga.function_zero_complete || vga.current_mode != 0x13 || vga.original_bios_observed
        || vga.generation != prior.generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(at), hi=byte(at+1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {std::pair{0x9d1cU,6U},{0x4d2cU,10U},
             {0x0bd7U,8U},{0x4b70U,0x4eU}})
        for (unsigned i=0;i<count;++i)
            if (byte(start+i)!=game[start-0x100U+i]) return std::nullopt;
    const auto offset=word(0x10a), segment=word(0x10c);
    if (!offset || !segment || !*segment || *offset>0x4200U || word(0x107)!=0xa000
        || byte(0xda05)!=1 || byte(0x07d8)!=0) return std::nullopt;
    const auto physical=static_cast<std::uint32_t>(*segment)*16U+*offset;
    const auto code=static_cast<std::uint32_t>(prior.game_segment)*16U;
    if (physical+0xbe00U>0xa0000U || (physical<code+0x10000U && physical+0xbe00U>code))
        return std::nullopt;
    return copy_millennium_dos_mcga_map_screen(memory,{prior.generation,*segment,*offset},false);
}

// $4d76 fills through video function 7, then copies the patterned border
// from $4cd1/$4cd9. List drawing remains a separate call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_mcga_completed_outline(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> text, std::uint16_t ts,
    std::span<const std::uint8_t> video, std::uint16_t vs,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error="MCGA completed outline requires owned row, drivers and saved screen";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction!=0x4d5f || prior.next_target!=0x4e4f || prior.si!=0x4a4e
        || prior.ax!=1 || !ts || !vs || prior.research_secondary_saved_generation!=prior.generation
        || !vga.function_zero_complete || vga.current_mode!=0x13 || vga.original_bios_observed
        || vga.generation!=prior.generation || game.size()!=54391
        || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size()!=4366 || to_hex(sha256(video))!="bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        return out;
    const auto cs=prior.game_segment;
    const auto byte=[&](std::uint16_t seg,unsigned at) -> std::optional<std::uint8_t> {
        if (at>0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg,static_cast<std::uint16_t>(at));
    };
    const auto word=[&](std::uint16_t seg,unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(seg,at), hi=byte(seg,at+1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    out.error="MCGA completed outline code differs";
    for (const auto& [start,count] : {std::pair{0x4cd1U,0x38U},{0x4d09U,0x17U},
             {0x4d33U,0xe4U},{0x4e4fU,0x27U},{0x04d8U,0x16U},{0x0498U,0x20U},
             {0x0124U,13U},{0x49caU,12U}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) {
                out.error += " at " + std::to_string(start+i); return out;
            }
    out.error="MCGA completed outline row differs";
    constexpr std::array<std::uint16_t,6> row{68,24,112,256,1,1};
    for (unsigned i=0;i<row.size();++i) if (word(cs,0x4a4eU+2U*i)!=row[i]) return out;
    out.error="MCGA completed outline vector or display differs";
    if (word(0,0x24c)!=0 || word(0,0x24e)!=ts || word(0,0x244)!=0 || word(0,0x246)!=vs
        || word(cs,0x107)!=0xa000 || byte(cs,0xda05)!=1 || byte(cs,0x07d8)!=0
        || byte(cs,0x07d9)!=1 || word(vs,0xa0)!=0 || word(vs,0xa2)!=0xa000
        || word(vs,0xa4)!=0 || word(vs,0xa6)!=0 || word(vs,0xa8)!=199 || word(vs,0xaa)!=319
        || word(cs,0x4b6e)!=40)
        {
            out.error += " cursor=" + std::to_string(byte(cs,0x07d8).value_or(255))
                + " bounds=" + std::to_string(byte(cs,0x07d9).value_or(255))
                + " stride=" + std::to_string(word(cs,0x4b6e).value_or(65535))
                + " mode=" + std::to_string(byte(cs,0xda05).value_or(255));
            return out;
        }
    out.error="MCGA completed outline video code differs";
    for (const auto& [start,count] : {std::pair{0U,0x13U},{0x30cU,0x14U},
             {0x319U,7U},{0x572U,0xc0U},{0x815U,0x0bU}})
        for (unsigned i=0;i<count;++i) if (byte(vs,start+i)!=video[start+i]) return out;
    const auto fill=byte(vs,0xb4), state=byte(vs,0xb0);
    if (!fill || !state) return out;
    const auto bg=step_millennium_dos_mcga_analysis_text(game,text,memory,vga,cs,ts,5,0);
    if (!bg.accepted) { out.error=bg.error; return out; }
    out.effects={"mcga-completed-outline-"+std::to_string(memory.revision()),true,{}};
    // The direct frame stores overlap each other and the function-7 fill.
    // Publish the final byte at each video address in a single admitted batch.
    std::map<unsigned, std::uint8_t> video_bytes;
    const auto put=[&](std::uint16_t seg,unsigned at,MemoryTransferElementWidth width,std::uint16_t value) {
        if (seg==0xa000 && width==MemoryTransferElementWidth::byte) {
            video_bytes[at]=static_cast<std::uint8_t>(value);
            return;
        }
        out.effects.effects.push_back({out.effects.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,seg,at},width,NativeRuntimeByteOrder::little_endian,value});
    };
    for (auto e : bg.effects.effects) {
        e.order=out.effects.effects.size()+1U; out.effects.effects.push_back(e);
    }
    using W=MemoryTransferElementWidth;
    for (const auto& [at,value] : {std::pair{0x7e6U,68U},{0x7e8U,174U},{0x7e2U,48U},{0x7e4U,552U},
             {0x4d20U,64U},{0x4d22U,20U},{0x4d24U,120U},{0x4d26U,264U}})
        put(cs,at,W::word,static_cast<std::uint16_t>(value));
    put(cs,0x4d7,W::byte,0); put(cs,0xda02,W::byte,15); put(cs,0x11e,W::byte,15);
    put(vs,0x8d,W::byte,0); put(vs,0x65b,W::byte,*state);
    // Function 7 clips its interior to the video driver's bounds.
    for (unsigned y=row[0];y<row[0]+row[2];++y)
        for (unsigned x=row[1];x<row[1]+row[3];++x)
            put(0xa000,y*320U+x,W::byte,*fill);
    // $4d99 subtracts four pixels and four scanlines. The direct MOVSW
    // border copies use linear addresses, including their right-edge wrap.
    const unsigned stride=*word(cs,0x4b6e);
    const unsigned origin=(row[0]-4U)*stride+row[1]-4U;
    const unsigned middle=(row[3]>>3U)*8U-2U;
    const auto pixel=[&](unsigned dest,unsigned source) {
        const auto value=byte(cs,source);
        if (!value) return false;
        put(0xa000,dest,W::byte,*value); return true;
    };
    const auto border=[&](unsigned dest,unsigned source) {
        for (unsigned x=0;x<4;++x) if (!pixel(dest+x,source+x)) return false;
        for (unsigned x=0;x<middle;++x) if (!pixel(dest+4U+x,source+4U+(x&1U))) return false;
        for (unsigned x=0;x<6;++x) if (!pixel(dest+4U+middle+x,source+6U+x)) return false;
        return true;
    };
    for (unsigned y=0;y<4;++y) if (!border(origin+y*stride,0x4cd9U+y*12U)) return {};
    for (unsigned y=0;y<row[2];++y) {
        const unsigned dest=origin+(y+4U)*stride;
        for (unsigned x=0;x<4;++x)
            if (!pixel(dest+x,0x4cd1U+x) || !pixel(dest+4U+middle+x,0x4cd5U+x)) return {};
    }
    for (unsigned y=0;y<4;++y)
        if (!border(origin+(row[2]+4U+y)*stride,0x4cd9U+(3U-y)*12U)) return {};
    for (const auto& [at,value] : video_bytes)
        out.effects.effects.push_back({out.effects.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,0xa000,at},
            W::byte,NativeRuntimeByteOrder::little_endian,value});
    out.checkpoint=prior; out.checkpoint.next_instruction=0x9d22; out.checkpoint.next_target=0;
    out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
