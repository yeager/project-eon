#pragma once

#include "engine/millennium_dos_research_secondary_geometry.hpp"
#include "engine/millennium_dos_research_secondary_draw.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include <map>

namespace eon {

// The same $4e17 rectangle as the EGA path, using the owned MCGA
// aperture and the MCGA driver's fill byte. No EGA port writes occur.
[[nodiscard]] inline MillenniumDosSecondaryDraw draw_millennium_dos_mcga_secondary_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    const MillenniumDosSecondaryGeometry& geometry, std::span<const std::uint8_t> video,
    std::uint16_t vs) {
    MillenniumDosSecondaryDraw out;
    out.requires_vga_port_commit = false;
    out.error = "MCGA secondary draw requires owned row six and video driver";
    if (!generation || !cs || !vs || !geometry.accepted || geometry.return_instruction != 0x4d5f
        || geometry.resume_target != 0x4e17
        || geometry.mouse_requests[0].function != 8 || geometry.mouse_requests[0].minimum != 52
        || geometry.mouse_requests[0].maximum != 166 || geometry.mouse_requests[1].function != 7
        || geometry.mouse_requests[1].minimum != 64 || geometry.mouse_requests[1].maximum != 568
        || !vga.function_zero_complete || vga.current_mode != 0x13 || vga.original_bios_observed
        || vga.generation != generation || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size() != 4366 || to_hex(sha256(video))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(seg,at), hi=byte(seg,at+1);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {std::pair{0x4e17U,0x38U},{0x04d8U,0x17U},
             {0x0498U,0x20U},{0x0124U,13U},{0x49caU,12U}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    for (const auto& [start,count] : {std::pair{0U,0x13U},{0x30cU,0x14U},
             {0x319U,7U},{0x572U,0xc0U},{0x815U,0x0bU}})
        for (unsigned i=0;i<count;++i) if (byte(vs,start+i)!=video[start+i]) return out;
    if (word(0,0x244)!=0 || word(0,0x246)!=vs || word(cs,0x107)!=0xa000
        || byte(cs,0xda13)!=6 || byte(cs,0xda05)!=1 || byte(cs,0x07d8)!=0
        || word(cs,0x07e2)!=64 || word(cs,0x07e4)!=568 || word(cs,0x07e6)!=52 || word(cs,0x07e8)!=166
        || word(vs,0xa0)!=0 || word(vs,0xa2)!=0xa000 || word(vs,0xa4)!=0
        || word(vs,0xa6)!=0 || word(vs,0xa8)!=199 || word(vs,0xaa)!=319) return out;
    constexpr std::array<unsigned,6> row{52,32,120,256,0,1};
    for (unsigned i=0;i<row.size();++i) if (word(cs,0x49caU+2U*i)!=row[i]) return out;
    const auto fill=byte(vs,0xb4), state=byte(vs,0xb0);
    if (!fill || !state) return out;
    out.effects={"millennium-mcga-secondary-draw-"+std::to_string(memory.revision()),true,{}};
    const auto dos=[&](std::uint16_t seg,unsigned at,MemoryTransferElementWidth width,std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,seg,at},width,NativeRuntimeByteOrder::little_endian,value});
    };
    using W=MemoryTransferElementWidth;
    for (const auto& [at,value]:{std::pair{0x4d20U,48U},{0x4d22U,28U},{0x4d24U,128U},{0x4d26U,264U}})
        dos(cs,at,W::word,static_cast<std::uint16_t>(value));
    dos(cs,0x04d7,W::byte,0); dos(cs,0xda02,W::byte,15); dos(cs,0x011e,W::byte,15);
    dos(vs,0x8d,W::byte,0); dos(vs,0x65b,W::byte,*state);
    std::map<unsigned,std::uint8_t> pixels;
    for (unsigned y=52;y<172;++y) for (unsigned x=32;x<288;++x) pixels[y*320U+x]=*fill;
    const auto pixel=[&](unsigned dst,unsigned src) {
        const auto value=byte(cs,src);
        if (!value) return false;
        pixels[dst]=*value; return true;
    };
    const auto border=[&](unsigned dest,unsigned source) {
        for(unsigned x=0;x<4;++x) if(!pixel(dest+x,source+x)) return false;
        for(unsigned x=0;x<254;++x) if(!pixel(dest+4U+x,source+4U+(x&1U))) return false;
        for(unsigned x=0;x<6;++x) if(!pixel(dest+258U+x,source+6U+x)) return false;
        return true;
    };
    const unsigned origin=48U*320U+28U;
    for(unsigned y=0;y<4;++y) if(!border(origin+y*320U,0x4cd9U+y*12U)) return {};
    for(unsigned y=0;y<120;++y) for(unsigned x=0;x<4;++x) {
        const unsigned dest=origin+(y+4U)*320U;
        if(!pixel(dest+x,0x4cd1U+x) || !pixel(dest+258U+x,0x4cd5U+x)) return {};
    }
    for(unsigned y=0;y<4;++y) if(!border(origin+(124U+y)*320U,0x4cd9U+(3U-y)*12U)) return {};
    for(const auto& [at,value]:pixels) dos(0xa000,at,W::byte,value);
    out.next_instruction=0x9fcd; out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
