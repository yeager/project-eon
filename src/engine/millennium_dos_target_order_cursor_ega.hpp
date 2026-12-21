#pragma once
#include "engine/millennium_dos_target_order_cursor_mcga.hpp"

namespace eon {

// Mode four saves four planes at $d74, then masks and draws the
// shifted cursor at $d9c. The $e28 return consumes the $b274 frame.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_target_order_cursor_ega(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "EGA cursor requires owned mode-four destination and graphics state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xc3c || prior.next_target
        || !prior.target_order_cursor_saved_si || !prior.target_order_cursor_destination
        || prior.ax != *prior.target_order_cursor_destination || prior.cx != 16 || (prior.dx & 0xffU) != 4
        || !vga.function_zero_complete || vga.original_bios_observed || vga.generation != prior.generation
        || vga.current_mode != 0x0e || vga.ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    constexpr unsigned required = (1U<<1)|(1U<<3)|(1U<<5)|(1U<<8);
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5]&3U) || gc[8]!=0xff) return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(at), hi=byte(at+1);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (*hi<<8));
    };
    const auto x=word(0x7da), y=word(0x7dc);
    if (byte(0xda05)!=4 || byte(0x7d8)!=1 || word(0x107)!=0xa000 || !x || !y
        || *x > 0x137 || *y < 0x88 || *y > 0xbc || prior.ax != *y*80U+(*x>>2U)
        || static_cast<unsigned>(prior.ax)+15U*80U+2U>=0x10000U) return out;
    for (const auto& [start,count] : {std::pair{0xc3cU,0x12U},{0xcaaU,8U},{0xd68U,0xc1U},{0xb274U,4U}})
        for (unsigned i=0;i<count;++i)
            if (byte(start+i)!=game[start-0x100+i]) return out;
    const unsigned shift=*word(0x7da)&7U;
    out.effects={"target-order-ega-cursor-"+std::to_string(prior.generation)+"-"+std::to_string(memory.revision()),true,{}};
    const auto put=[&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t val) {
        out.effects.effects.push_back({out.effects.effects.size()+1,loc,width,NativeRuntimeByteOrder::little_endian,val});
    };
    const auto dos=[&](unsigned at,std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,at},MemoryTransferElementWidth::byte,value);
    };
    put({NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0x7ea},MemoryTransferElementWidth::word,shift);
    for (unsigned plane=0;plane<4;++plane) for (unsigned row=0;row<16;++row) {
        const auto image=word(0x962+row*2), mask=word(0x982+row*2);
        if (!image || !mask) { out.effects={}; return out; }
        std::uint16_t m=*mask, bits=*image;
        std::uint8_t mt=0xff, bt=0;
        for (unsigned s=0;s<shift;++s) {
            const auto mc=m&1U, bc=bits&1U;
            m=static_cast<std::uint16_t>((m>>1U)|0x8000U);
            bits>>=1U;
            mt=static_cast<std::uint8_t>((mt>>1U)|(mc<<7U));
            bt=static_cast<std::uint8_t>((bt>>1U)|(bc<<7U));
        }
        const std::uint8_t keep[]={static_cast<std::uint8_t>(m>>8),static_cast<std::uint8_t>(m),mt};
        const std::uint8_t ink[]={static_cast<std::uint8_t>(bits>>8),static_cast<std::uint8_t>(bits),bt};
        for (unsigned col=0;col<3;++col) {
            const unsigned at=prior.ax+row*80U+col;
            const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::ega_planar,static_cast<std::uint16_t>(plane),at};
            const auto old=memory.read_byte(loc);
            if (!old) { out.effects={}; return out; }
            dos(0x7fa+plane*48U+row*3U+col,*old);
            put(loc,MemoryTransferElementWidth::byte,static_cast<std::uint8_t>((*old&keep[col])|ink[col]));
        }
    }
    out.checkpoint=prior;
    out.checkpoint.next_instruction=0xb277;
    out.checkpoint.si=*prior.target_order_cursor_saved_si;
    out.checkpoint.target_order_cursor_saved_si.reset();
    out.checkpoint.target_order_cursor_destination.reset();
    out.checkpoint.ax=0x0410;
    out.checkpoint.cx=static_cast<std::uint16_t>(shift); out.checkpoint.dx=0x3c5;
    out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
