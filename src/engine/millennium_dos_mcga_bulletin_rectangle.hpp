#pragma once

#include "engine/millennium_dos_mcga_analysis_text.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"
#include "engine/millennium_dos_f9_busy_bulletin.hpp"

namespace eon {

// $4d33 resumes after the bulletin's $4b70 save. MCGA's $4d76
// branch fills the interior through video function 7, then copies the
// original border words from $4cd1/$4cd9 directly to A000.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult draw_millennium_dos_mcga_busy_bulletin_rectangle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::span<const std::uint8_t> video, std::uint16_t video_segment,
    std::span<const std::uint8_t> text, std::uint16_t text_segment) {
    MillenniumDosPostGxSequenceResult out;
    out.error="MCGA bulletin rectangle requires the owned saved panel and drivers";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.busy_bulletin_active || prior.next_instruction!=0x4d33
        || prior.next_target || prior.ax!=0x15 || !video_segment || !text_segment
        || !vga.function_zero_complete || vga.current_mode!=0x13 || vga.original_bios_observed
        || vga.generation!=prior.generation || game.size()!=54391
        || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size()!=4366 || to_hex(sha256(video))!="bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        return out;
    const auto byte=[&](std::uint16_t segment,unsigned at)->std::optional<std::uint8_t> {
        if (at>0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment,static_cast<std::uint16_t>(at));
    };
    const auto word=[&](std::uint16_t segment,unsigned at)->std::optional<std::uint16_t> {
        const auto lo=byte(segment,at),hi=byte(segment,at+1);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    const auto cs=prior.game_segment;
    for (const auto& [start,count] : {std::pair{0x4cd1U,0x38U},{0x4d09U,0x17U},
             {0x4d33U,0xe4U},{0x04d8U,0x10U},{0x0498U,0x20U},{0x06cfU,0x0cU},{0xbe2eU,0x0eU}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    for (const auto& [start,count] : {std::pair{0U,0x13U},{0x30cU,0x14U},
             {0x319U,7U},{0x572U,0xc0U},{0x815U,0x0bU}})
        for (unsigned i=0;i<count;++i)
            if (byte(video_segment,start+i)!=video[start+i]) return out;
    if (word(0,0x244)!=0 || word(0,0x246)!=video_segment || word(cs,0x107)!=0xa000
        || byte(cs,0xda05)!=1 || byte(cs,0x07d8)!=0
        || word(video_segment,0xa0)!=0 || word(video_segment,0xa2)!=0xa000
        || word(video_segment,0xa4)!=0 || word(video_segment,0xa6)!=0
        || word(video_segment,0xa8)!=199 || word(video_segment,0xaa)!=319) return out;
    const auto row=0x4a7eU;
    if (word(cs,row)!=40 || word(cs,row+2)!=8 || word(cs,row+4)!=82
        || word(cs,row+6)!=304 || word(cs,row+8)!=0 || word(cs,row+10)!=0) return out;
    const auto fill=byte(video_segment,0xb4), state=byte(video_segment,0xb0);
    if (!fill || !state) return out;
    const auto colour=step_millennium_dos_mcga_analysis_text(
        game,text,memory,vga,cs,text_segment,5,0);
    if (!colour.accepted) { out.error=colour.error; return out; }
    out.effects={"millennium-mcga-bulletin-rectangle-"+std::to_string(prior.generation)
        +"-"+std::to_string(memory.revision()),true,{}};
    const auto put=[&](NativeRuntimeLocation location, MemoryTransferElementWidth width,std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size()+1U,location,width,
            NativeRuntimeByteOrder::little_endian,value});
    };
    const auto dos=[&](std::uint16_t seg,unsigned at,std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented,seg,at},MemoryTransferElementWidth::byte,value);
    };
    for (const auto& effect:colour.effects.effects) {
        auto copy=effect; copy.order=out.effects.effects.size()+1U; out.effects.effects.push_back(copy);
    }
    dos(cs,0x4d7,0); dos(video_segment,0xaf,0); // $4d8 calls video function 4.
    dos(cs,0xda02,15); dos(cs,0x11e,15);
    dos(video_segment,0x65b,*state); // function 7's state-dependent opcode.
    for (unsigned y=40;y<122;++y) for (unsigned x=8;x<312;++x)
        dos(0xa000,y*320U+x,*fill);
    const auto border=[&](unsigned y,unsigned pattern) {
        const auto put_pixel=[&](unsigned x,unsigned at) {
            const auto v=byte(cs,at);
            if (!v) throw std::runtime_error("MCGA bulletin border is unowned");
            dos(0xa000,y*320U+x,*v);
        };
        for (unsigned x=0;x<4;++x) put_pixel(4+x,pattern+x);
        for (unsigned x=0;x<302;++x) put_pixel(8+x,pattern+4+(x&1U));
        for (unsigned x=0;x<6;++x) put_pixel(310+x,pattern+6+x);
    };
    try {
        for (unsigned y=36;y<40;++y) border(y,0x4cd9U+(y-36)*12U);
        for (unsigned y=40;y<122;++y) {
            for (unsigned x=0;x<4;++x) {
                const auto left=byte(cs,0x4cd1U+x),right=byte(cs,0x4cd5U+x);
                if (!left || !right) return {};
                dos(0xa000,y*320U+4+x,*left); dos(0xa000,y*320U+312+x,*right);
            }
        }
        for (unsigned y=122;y<126;++y) border(y,0x4cd9U+(125-y)*12U);
    } catch (const std::exception& e) { out.error=e.what(); return out; }
    const auto offset=word(cs,0x10a),segment=word(cs,0x10c);
    if (!offset || !segment || !*segment || *offset>0x4200U) return out;
    out.checkpoint=prior;
    out.checkpoint.f5_saved_segment=*segment; out.checkpoint.f5_saved_offset=*offset;
    out.checkpoint.ax=0x15f; out.checkpoint.next_instruction=0xbe39; out.checkpoint.next_target=0x0666;
    out.accepted=true; out.error.clear(); return out;
}

// $7401 calls the same $4bf7 inverse copy as the map, in MCGA's
// linear aperture. The saved buffer must still match the $4b70 receipt.
[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_mcga_busy_bulletin_screen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosResearchSavedScreen saved, std::string_view saved_sha256) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "MCGA bulletin restore requires the owned $7401 caller and saved aperture";
    if (!millennium_dos_busy_bulletin_code_owned(game, prior, memory)
        || !prior.busy_bulletin_active || prior.next_instruction != 0x7401 || prior.next_target != 0x4bf7
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x13
        || vga.generation != prior.generation || saved.generation != prior.generation
        || !saved.segment || saved.offset > 0x4200U
        || memory.read_dos_owned_byte(prior.game_segment, 0xda41).value_or(0) == 0
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0xda05) != 1) return out;
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(prior.game_segment, at);
        const auto hi = memory.read_dos_owned_byte(prior.game_segment, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment)
        return out;
    const auto physical = static_cast<std::uint32_t>(saved.segment) * 16U + saved.offset;
    const auto code = static_cast<std::uint32_t>(prior.game_segment) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return out;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(0xbe00);
    for (unsigned i = 0; i < 0xbe00U; ++i) {
        const auto value = memory.read_dos_owned_byte(saved.segment, static_cast<std::uint16_t>(saved.offset + i));
        if (!value) return out;
        bytes.push_back(*value);
    }
    if (to_hex(sha256(bytes)) != saved_sha256) return out;
    auto copy = copy_millennium_dos_mcga_map_screen(memory, saved, true);
    if (!copy) return out;
    out.effects = std::move(*copy);
    out.next_instruction = 0x7401;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
