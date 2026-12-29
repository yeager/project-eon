#pragma once

#include "engine/millennium_dos_file_panel_draw.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include <map>

namespace eon {

// $74c7 restores the saved aperture through $4d36. The caller's
// subsequent text and replacement hit-list setup remain separate services.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_mcga_file_panel_screen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosResearchSavedScreen saved, std::string_view saved_sha256) {
    MillenniumDosF4EgaScreenRestore out;
    out.error="MCGA file restore requires the owned callback and saved aperture";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.cx!=0x74c7 || prior.next_instruction!=0x74ca || prior.next_target!=0x4d36
        || prior.ax!=0x22 || saved.generation!=prior.generation || !saved.segment || saved.offset>0x4200U
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode!=0x13
        || vga.generation!=prior.generation || game.size()!=54391 || to_hex(sha256(game))
            !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte=[&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(at)); };
    const auto word=[&](unsigned at)->std::optional<std::uint16_t> {
        const auto lo=byte(at),hi=byte(at+1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {std::pair{0x74c7U,0x0dU},{0x4d36U,0x0aU},
             {0x4bf7U,0x70U},{0x0bd7U,8U}})
        for (unsigned i=0;i<count;++i)
            if (byte(start+i)!=game[start-0x100U+i]) return out;
    if (word(0x0107)!=0xa000 || word(0x010a)!=saved.offset || word(0x010c)!=saved.segment
        || word(0x75aa)!=0x74c7 || word(0x75a6)!=0x3207 || byte(0x07d8)!=0 || byte(0xda05)!=1)
        return out;
    const auto physical=static_cast<std::uint32_t>(saved.segment)*16U+saved.offset;
    const auto code=static_cast<std::uint32_t>(prior.game_segment)*16U;
    if (physical+0xbe00U>0xa0000U || (physical<code+0x10000U && physical+0xbe00U>code))
        return out;
    const auto hash=fingerprint_millennium_dos_secondary_screen(memory,saved.segment,saved.offset);
    if (!hash || *hash!=saved_sha256) return out;
    auto copy=copy_millennium_dos_mcga_map_screen(memory,saved,true);
    if (!copy) return out;
    out.effects=std::move(*copy);
    out.next_instruction=0x74cd;
    out.accepted=true;
    out.error.clear();
    return out;
}

// $7425 and $752b call $4d2c. Its $4b70 subcall copies the MCGA aperture.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch>
save_millennium_dos_mcga_file_panel_screen(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    const bool industry=prior.cx==0x7521 && prior.next_instruction==0x752e && prior.ax==0x1d;
    const bool colony=prior.cx==0x71ca && prior.next_instruction==0x71ef && prior.ax==0x18;
    const bool file=prior.cx==0x7415 && prior.next_instruction==0x7425 && prior.ax==0x22;
    const bool queue=prior.cx==0x6faa && prior.next_instruction==0x6fd7 && prior.ax==0x16;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || (!industry && !colony && !file && !queue)
        || prior.next_target!=0x4d2c || !vga.function_zero_complete
        || vga.current_mode!=0x13 || vga.original_bios_observed || vga.generation!=prior.generation
        || game.size()!=54391 || to_hex(sha256(game))
            !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte=[&](unsigned at) -> std::optional<std::uint8_t> {
        if (at>0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(at));
    };
    const auto word=[&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(at),hi=byte(at+1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {queue ? std::pair{0x6fd4U,6U} : colony ? std::pair{0x71caU,0x57U} : industry ? std::pair{0x7521U,0x0dU} : std::pair{0x7422U,9U},{0x4d2cU,10U},
             {0x0bd7U,8U},{0x4b70U,0x4eU}})
        for (unsigned i=0;i<count;++i)
            if (byte(start+i)!=game[start-0x100U+i]) return std::nullopt;
    const auto offset=word(0x10a),segment=word(0x10c);
    if (!offset || !segment || !*segment || *offset>0x4200U || word(0x107)!=0xa000
        || byte(0xda05)!=1 || (file && byte(0xda13)!=5) || byte(0x07d8)!=0) return std::nullopt;
    const auto physical=static_cast<std::uint32_t>(*segment)*16U+*offset;
    const auto code=static_cast<std::uint32_t>(prior.game_segment)*16U;
    if (physical+0xbe00U>0xa0000U || (physical<code+0x10000U && physical+0xbe00U>code))
        return std::nullopt;
    return copy_millennium_dos_mcga_map_screen(memory,{prior.generation,*segment,*offset},false);
}

// $4d36 fills the file panel or either of its two inner rectangles. The
// original MCGA driver fills the interior and copies the border words.
[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_mcga_file_panel_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const std::uint8_t> video,
    std::uint16_t vs, bool queue_body=false) {
    MillenniumDosFilePanelDraw out;
    const bool preview=prior.target_list_active && prior.next_instruction==0xb7c7
        && prior.next_target==0x4d36 && prior.ax==0x12;
    const bool research=prior.cx==0xb01b && prior.next_instruction==0x4d33
        && !prior.next_target && prior.ax==5;
    const bool main=prior.next_instruction==0x4d5f && prior.next_target==0x4e17
        && prior.si==0x4b1a && prior.ax==15;
    const bool industry=prior.cx==0x7521 && prior.next_instruction==0x752e
        && prior.next_target==0x4d2c && prior.ax==0x1d;
    const bool colony=prior.cx==0x71ca && ((prior.next_instruction==0x71ef
        && prior.next_target==0x4d2c && prior.ax==0x18) || (prior.next_instruction==0x71f5
        && prior.next_target==0x4d36 && prior.ax==0x19));
    const bool queue=prior.cx==0x6faa && prior.next_instruction==0x6fd7
        && prior.next_target==0x4d2c && prior.ax==0x16;
    const bool first=prior.next_instruction==0xc989 && prior.next_target==0x4d36 && prior.ax==0x23;
    const bool second=prior.next_instruction==0xc98f && prior.next_target==0x4d36 && prior.ax==0x27;
    const bool colony_detail=prior.cx==0x71ca && prior.next_instruction==0x7771
        && prior.next_target==0x4d36 && prior.ax==0x1f;
    if ((!main && !first && !second && !industry && !colony && !queue && !colony_detail && !preview && !research) || (queue_body && !queue) || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || (!industry && !colony && !queue && !colony_detail && !preview && !research && prior.cx!=0x7415) || !vs
        || !vga.function_zero_complete || vga.current_mode!=0x13 || vga.original_bios_observed
        || vga.generation!=prior.generation || game.size()!=54391 || video.size()!=4366
        || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(video))!="bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        return out;
    const auto byte=[&](std::uint16_t seg,unsigned at) -> std::optional<std::uint8_t> {
        if (at>0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg,static_cast<std::uint16_t>(at));
    };
    const auto word=[&](std::uint16_t seg,unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(seg,at),hi=byte(seg,at+1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    const auto cs=prior.game_segment;
    const unsigned row=research ? 0x49beU : preview ? 0x4a5aU : colony_detail ? 0x4af6U : queue ? (queue_body ? 0x4a96U : 0x4a8aU) : colony ? (prior.ax==0x18 ? 0x4aa2U : 0x4aaeU) : industry ? 0x4adeU : main ? 0x4b1aU : first ? 0x4b26U : 0x4b56U;
    for (const auto& [start,count] : {std::pair{0x4d36U,0x35U},{0x4e17U,0x38U},
             {0x4d09U,0x17U},{0x04d8U,0x16U},{0x0498U,0x20U},{0x0124U,13U},{row,12U}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    for (const auto& [start,count] : {std::pair{0U,0x13U},{0x30cU,0x14U},
             {0x319U,7U},{0x572U,0xc0U},{0x815U,0x0bU}})
        for (unsigned i=0;i<count;++i) if (byte(vs,start+i)!=video[start+i]) return out;
    const std::array<unsigned,6> r=research ? std::array<unsigned,6>{52,32,120,256,0,1} : preview ? std::array<unsigned,6>{68,64,80,184,15,1} : colony_detail ? std::array<unsigned,6>{158,24,26,256,8,0} : colony ? (prior.ax==0x18 ? std::array<unsigned,6>{40,24,8,208,15,0}
            : std::array<unsigned,6>{56,24,82,208,0,1}) : queue ? (queue_body ? std::array<unsigned,6>{64,8,106,304,0,1}
            : std::array<unsigned,6>{40,8,16,304,15,0}) : industry ? std::array<unsigned,6>{44,136,68,168,0,0}
        : main ? std::array<unsigned,6>{38,8,68,304,15,1}
        : std::array<unsigned,6>{56,first ? 24U : 176U,40,120,7,0};
    for (unsigned i=0;i<r.size();++i) if (word(cs,row+i*2U)!=r[i]) return out;
    if (word(0,0x244)!=0 || word(0,0x246)!=vs || word(cs,0x107)!=0xa000
        || byte(cs,0xda05)!=1 || byte(cs,0x07d8)!=0 || byte(cs,0x07d9)!=(preview ? 0 : 1)
        || word(vs,0xa0)!=0 || word(vs,0xa2)!=0xa000 || word(vs,0xa4)!=0
        || word(vs,0xa6)!=0 || word(vs,0xa8)!=199 || word(vs,0xaa)!=319) return out;
    const auto fill=byte(vs,0xb4),state=byte(vs,0xb0);
    if (!fill || !state) return out;
    out.effects={"millennium-mcga-file-panel-rectangle-"+std::to_string(memory.revision()),true,{}};
    std::map<unsigned,std::uint8_t> pixels;
    const auto dos=[&](std::uint16_t seg,unsigned at,MemoryTransferElementWidth width,std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size()+1U,
            {NativeRuntimeAddressSpace::dos_segmented,seg,at},width,NativeRuntimeByteOrder::little_endian,value});
    };
    using W=MemoryTransferElementWidth;
    for (const auto& [at,value] : {std::pair{0x4d20U,r[0]-4U},{0x4d22U,r[1]-4U},
             {0x4d24U,r[2]+8U},{0x4d26U,r[3]+8U}})
        dos(cs,at,W::word,static_cast<std::uint16_t>(value));
    if (queue_body)
        for (const auto& [at,value] : {std::pair{0x07e6U,64U},{0x07e8U,164U},
                 {0x07e2U,16U},{0x07e4U,616U}})
            dos(cs,at,W::word,static_cast<std::uint16_t>(value));
    if (colony && prior.ax==0x19)
        for (const auto& [at,value] : {std::pair{0x07e6U,56U},{0x07e8U,132U},
                 {0x07e2U,48U},{0x07e4U,456U}})
            dos(cs,at,W::word,static_cast<std::uint16_t>(value));
    dos(cs,0x04d7,W::byte,0); dos(cs,0xda02,W::byte,r[4]); dos(cs,0x011e,W::byte,r[4]);
    dos(vs,0x8d,W::byte,0); dos(vs,0x65b,W::byte,*state);
    for (unsigned y=r[0];y<r[0]+r[2];++y)
        for (unsigned x=r[1];x<r[1]+r[3];++x) pixels[y*320U+x]=*fill;
    const unsigned origin=(r[0]-4U)*320U+r[1]-4U, middle=(r[3]>>3U)*8U-2U;
    const auto pixel=[&](unsigned dst,unsigned src) {
        const auto value=byte(cs,src);
        if (!value) return false;
        pixels[dst]=*value; return true;
    };
    const auto border=[&](unsigned dest,unsigned source) {
        for (unsigned x=0;x<4;++x) if (!pixel(dest+x,source+x)) return false;
        for (unsigned x=0;x<middle;++x) if (!pixel(dest+4U+x,source+4U+(x&1U))) return false;
        for (unsigned x=0;x<6;++x) if (!pixel(dest+4U+middle+x,source+6U+x)) return false;
        return true;
    };
    for (unsigned y=0;y<4;++y) if (!border(origin+y*320U,0x4cd9U+y*12U)) return out;
    for (unsigned y=0;y<r[2];++y) {
        const unsigned dest=origin+(y+4U)*320U;
        for (unsigned x=0;x<4;++x)
            if (!pixel(dest+x,0x4cd1U+x) || !pixel(dest+4U+middle+x,0x4cd5U+x)) return out;
    }
    for (unsigned y=0;y<4;++y)
        if (!border(origin+(r[2]+4U+y)*320U,0x4cd9U+(3U-y)*12U)) return out;
    for (const auto& [at,value] : pixels) dos(0xa000,at,W::byte,value);
    out.return_instruction=research ? 0x4d6a : preview ? 0xb7c7 : colony_detail ? 0x7771 : colony ? (prior.ax==0x18 ? 0x71ef : 0x71f5) : queue ? (queue_body ? 0x6fdd : 0x6fd7) : industry ? 0x7534 : main ? 0x7428 : first ? 0xc98c : 0xc992;
    out.accepted=true; out.error.clear();
    return out;
}

} // namespace eon
