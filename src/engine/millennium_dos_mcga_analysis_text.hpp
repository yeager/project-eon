#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_f4_selected_text.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/native_runtime_memory.hpp"
#include <algorithm>

namespace eon {

struct MillenniumDosMcgaAnalysisTextStep {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
};

// Bounded $073c/$04ef and INT $93h operations for the MCGA text driver.
// Glyphs are read from the admitted VGATXT image in owned DOS memory.
[[nodiscard]] inline MillenniumDosMcgaAnalysisTextStep step_millennium_dos_mcga_analysis_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t game_segment, std::uint16_t driver_segment,
    std::uint8_t ah, std::uint16_t argument) {
    MillenniumDosMcgaAnalysisTextStep out;
    out.error = "MCGA text requires owned VGATXT, video mode and caller";
    if (!game_segment || !driver_segment || !vga.function_zero_complete || vga.current_mode != 0x13
        || vga.original_bios_observed || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 1024 || to_hex(sha256(driver))
            != "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
        || (ah != 1 && ah != 2 && ah != 3 && ah != 4 && ah != 5)) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto matches = [&](std::uint16_t seg, unsigned at, std::span<const std::uint8_t> source) {
        for (std::size_t i = 0; i < source.size(); ++i)
            if (byte(seg, at + static_cast<unsigned>(i)) != source[i]) return false;
        return true;
    };
    if (byte(0, 0x24c) != 0 || byte(0, 0x24d) != 0
        || byte(0, 0x24e) != static_cast<std::uint8_t>(driver_segment)
        || byte(0, 0x24f) != static_cast<std::uint8_t>(driver_segment >> 8U)
        || !matches(driver_segment, 0, driver.first(31))
        || !matches(game_segment, 0x073c, game.subspan(0x63c, 0x42))
        // $06db is the mutable numeric formatting flag. The numeric helper
        // starts at $06dc and writes that flag while emitting digits.
        || !matches(game_segment, 0x06dc, game.subspan(0x5dc, 0x60))
        || !byte(game_segment, 0x06db) || *byte(game_segment, 0x06db) > 2
        || byte(game_segment, 0xda05) != 1) return out;
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=byte(seg,at), hi=byte(seg,at+1);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::vga,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler=session.profile().handler_offsets[ah];
        const unsigned length=ah==1 ? 0x5fU : ah==2 ? 0x5aU : ah==3 ? 6U : 5U;
        if (handler + length > driver.size() || !matches(driver_segment,handler,driver.subspan(handler,length)))
            return out;
        out.effects={"millennium-mcga-analysis-text-"+std::to_string(memory.revision()),true,{}};
        const auto put=[&](std::uint16_t seg,unsigned at,MemoryTransferElementWidth width,std::uint16_t val) {
            out.effects.effects.push_back({out.effects.effects.size()+1U,
                {NativeRuntimeAddressSpace::dos_segmented,seg,at},width,NativeRuntimeByteOrder::little_endian,val});
        };
        if (ah==3 || ah==4 || ah==5) {
            const auto row=std::min<unsigned>(argument>>8U,24U);
            const auto value=ah==3 ? row*2560U+(argument&255U)*8U : argument;
            if ((ah==3 && ((argument&255U)>39U || value>61752U)) || (ah!=3 && argument>255U)) return out;
            const auto call=session.observe_call({1,driver_segment,handler,ah,
                static_cast<std::uint8_t>(argument),static_cast<std::uint16_t>(value),0,0});
            if (ah==4 || ah==5)
                put(game_segment,ah==4 ? 0x11e : 0x11f,MemoryTransferElementWidth::byte,argument);
            for (const auto& w:call.writes)
                put(w.segment,w.offset,w.width_bytes==1 ? MemoryTransferElementWidth::byte
                    : MemoryTransferElementWidth::word,w.value);
        } else {
            if (argument<0x20 || argument>255) return out;
            const unsigned glyph=argument-(argument>=0x80 ? 0x25U : 0x20U);
            const unsigned source=0x58U+glyph*8U;
            if (source+8U>0x330U || !matches(driver_segment,source,driver.subspan(source,8))) {
                out.error += " source=" + std::to_string(source) + " font-mismatch"; return out;
            }
            const auto cursor=word(driver_segment,0x20);
            const auto fg=byte(driver_segment,0x24), bg=byte(driver_segment,0x25);
            if (!cursor || *cursor>61752U || !fg || !bg) {
                out.error += " cursor-or-color"; return out;
            }
            for (unsigned row=0;row<8;++row) {
                const auto bits=byte(driver_segment,source+row);
                if (!bits) return out;
                for (unsigned col=0;col<8;++col) {
                    const bool ink=(*bits & (0x80U>>col))!=0;
                    if (ink || ah==1)
                        put(0xa000,*cursor+row*320U+col,MemoryTransferElementWidth::byte,ink ? *fg : *bg);
                }
            }
            put(driver_segment,0x20,MemoryTransferElementWidth::word,static_cast<std::uint16_t>(*cursor+8U));
        }
        out.accepted=true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error=e.what(); return out; }
}

// One admitted English analysis bank operation. The caller handles $16
// positioning separately and commits each returned batch before the next op.
[[nodiscard]] inline MillenniumDosF4SelectedTextStep step_millennium_dos_mcga_analysis_bank(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t game_segment,
    std::uint16_t bank_segment, std::uint16_t driver_segment, std::uint16_t index,
    std::uint16_t offset) {
    MillenniumDosF4SelectedTextStep out;
    out.error="MCGA analysis bank is detached from its owned stream";
    if (!bank_segment || (index!=0xbf && index!=0xd5 && index!=0x43 && index!=0x45 && index!=0x47)
        || bank.size()!=12494 || to_hex(sha256(bank))!="1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || offset>=bank.size() || memory.read_dos_owned_byte(game_segment,0x05c8)!=1) return out;
    const auto byte=[&](unsigned at) -> std::optional<std::uint8_t> {
        return at<bank.size() ? memory.read_dos_owned_byte(bank_segment,static_cast<std::uint16_t>(at)) : std::nullopt;
    };
    const unsigned start=bank[index*2U] | (static_cast<unsigned>(bank[index*2U+1U])<<8U);
    if (byte(index*2U)!=bank[index*2U] || byte(index*2U+1U)!=bank[index*2U+1U]
        || offset<start || offset-start>=64U) return out;
    unsigned at=start;
    while (at<offset) {
        if (at>=bank.size() || !bank[at]) return out;
        const auto op=bank[at];
        const unsigned length=op==0x10 || op==0x11 ? 2U : op==0x16 ? 3U : 1U;
        if (at+length>bank.size()) return out;
        for(unsigned j=0;j<length;++j) if(byte(at+j)!=bank[at+j]) return out;
        at+=length;
    }
    if (at!=offset || byte(offset)!=bank[offset]) return out;
    const auto op=bank[offset];
    out.effects={"millennium-mcga-analysis-bank-"+std::to_string(memory.revision()),true,{}};
    if (!op || op==0x0d) {
        out.accepted=true; out.complete=!op; out.next_offset=offset+1U; out.error.clear(); return out;
    }
    if (op==0x16 || (op<0x20 && op!=0x10 && op!=0x11)) return out;
    const bool color=op==0x10 || op==0x11;
    if (color && (offset+1U>=bank.size() || byte(offset+1U)!=bank[offset+1U])) return out;
    const auto ah=static_cast<std::uint8_t>(color ? (op==0x10 ? 4 : 5) : 2);
    const auto value=static_cast<std::uint8_t>(color ? bank[offset+1U] : op);
    const auto step=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga,
        game_segment,driver_segment,ah,value);
    if (!step.accepted) { out.error=step.error; return out; }
    out.effects=step.effects;
    out.accepted=true; out.next_offset=offset+(color ? 2U : 1U); out.error.clear(); return out;
}

} // namespace eon
