#pragma once

#include "engine/millennium_dos_target_preview.hpp"
#include "engine/millennium_dos_f4_ega_rectangle.hpp"

namespace eon {

// $b7be calls $0edb. The cursor was hidden by $9ebc before
// $b0bc entered this preview, so $0bd7 returns immediately.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_target_preview_rectangle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Target preview requires the hidden cursor and owned call";
    if (!prior.target_list_active || !prior.generation || !prior.game_segment || !prior.eon_owned
        || !prior.map_navigation || prior.original_execution_observed || prior.next_instruction!=0xb0bc
        || prior.next_target!=0xb7bc || game.size()!=54391 || to_hex(sha256(game))
        !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte=[&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(at));
    };
    for (const auto& [start,count]:{std::pair{0xb0b9U,6U},{0xb7bcU,0x0bU},{0x0edbU,0x0fU},{0x0bd7U,8U}})
        for (unsigned i=0;i<count;++i)
            if (byte(start+i)!=game[start-0x100U+i]) return out;
    if (byte(0x07d8)!=0 || byte(0xda1e)!=0
        || (byte(0xda05)!=4 && byte(0xda05)!=1)) return out;
    out.effects={"target-preview-hide-"+std::to_string(memory.revision()),true,{
        {1,{NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0x0eda},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,0},
        {2,{NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0x07d9},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,0}}};
    out.checkpoint=prior; out.checkpoint.next_instruction=0xb7c7;
    out.checkpoint.next_target=0x4d36; out.checkpoint.ax=0x12;
    out.accepted=true; out.error.clear(); return out;
}

// $b7c4 calls $4d36 without the screen copy. Row $12 selects
// $4a5a; the EGA $4e17 path expands it by four pixels on each edge.
[[nodiscard]] inline MillenniumDosF4EgaRectangle draw_millennium_dos_target_preview_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> text, std::uint16_t ts,
    std::span<const std::uint8_t> video, std::uint16_t vs) {
    MillenniumDosF4EgaRectangle out;
    out.error = "Target preview rectangle requires owned EGA state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || !prior.map_navigation
        || prior.original_execution_observed || prior.next_instruction != 0xb7c7
        || prior.next_target != 0x4d36 || prior.ax != 0x12 || !ts || !vs
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.generation != prior.generation || vga.ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text.size() != 2040 || to_hex(sha256(text))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(seg,at), hi=byte(seg,at+1);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    const auto cs=prior.game_segment;
    constexpr unsigned required=0x13aU;
    const auto& gc=vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required)!=required
        || gc[1] || gc[3] || (gc[5]&3U) || gc[8]!=255
        || word(0,0x24c)!=0 || word(0,0x24e)!=ts || word(0,0x244)!=0 || word(0,0x246)!=vs
        || word(cs,0x107)!=0xa000 || byte(cs,0xda05)!=4 || byte(cs,0x07d8)!=0
        || word(cs,0x4d28)!=7 || word(cs,0x4d2a)!=15) return out;
    for (const auto& [start,count] : {std::pair{0xb7bcU, 0x0bU}, {0x4a5aU,12U},
            {0x4d36U,0x40U}, {0x4e17U,0x38U}, {0x04d8U,0x16U}, {0x0498U,0x20U}, {0x0124U,13U}})
        for (unsigned i=0;i<count;++i)
            if (byte(cs,start+i)!=game[start-0x100U+i]) return out;
    for (const auto& [start,count] : {std::pair{0U,0x40U}, {0x027aU,0x28U},
            {0x029bU,8U}, {0x02a3U,0x75U}, {0x0571U,0x107U}, {0x0b31U,0xe6U}, {0x0c17U,0x11U}})
        for (unsigned i=0;i<count;++i) if (byte(vs,start+i)!=video[start+i]) return out;
    constexpr std::array<std::uint16_t,6> row{68,64,80,184,15,1};
    for (unsigned i=0;i<row.size();++i) if (word(cs,0x4a5aU+2*i)!=row[i]) return out;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video,MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text,MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)),ts,ts,0});
        for (unsigned ah : {4U,5U}) {
            const auto h=session.profile().handler_offsets[ah];
            if (h+17U>text.size()) return out;
            for (unsigned i=0;i<17;++i) if (byte(ts,h+i)!=text[h+i]) return out;
        }
        out.effects={"target-preview-rectangle-"+std::to_string(memory.revision()),true,{}};
        const auto put=[&](NativeRuntimeLocation at,MemoryTransferElementWidth width,std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size()+1U,at,width,
                NativeRuntimeByteOrder::little_endian,value});
        };
        using W=MemoryTransferElementWidth;
        const auto dos=[&](unsigned at,W width,std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented,cs,at},width,value);
        };
        for (const auto& call : {session.observe_call({1,ts,session.profile().handler_offsets[5],5,15,0,0,0}),
                                  session.observe_call({2,ts,session.profile().handler_offsets[4],4,0,0,0,0})})
            for (const auto& w:call.writes)
                put({NativeRuntimeAddressSpace::dos_segmented,w.segment,w.offset},
                    w.width_bytes==1?W::byte:W::word,w.value);
        dos(0x011f,W::byte,15);
        for (const auto& [at,value]:{std::pair{0x4d20U,64U},{0x4d22U,60U},{0x4d24U,88U},{0x4d26U,192U}})
            dos(at,W::word,static_cast<std::uint16_t>(value));
        for (const auto& [at,value]:{std::pair{0x04d7U,0U},{0xda02U,15U},{0x011eU,15U}})
            dos(at,W::byte,static_cast<std::uint16_t>(value));
        put({NativeRuntimeAddressSpace::dos_segmented,vs,0x008d},W::byte,0);
        for (unsigned p=0;p<4;++p) for (unsigned y=64;y<152;++y) for (unsigned x=15;x<63;++x)
            put({NativeRuntimeAddressSpace::ega_planar,static_cast<std::uint16_t>(p),y*80+x},
                W::byte,p<3?255:0);
        out.next_instruction=0x4d6a; out.accepted=true; out.error.clear();
    } catch (const std::exception& e) { out.effects={}; out.error=e.what(); }
    return out;
}

} // namespace eon
