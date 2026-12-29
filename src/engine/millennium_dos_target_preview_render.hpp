#pragma once

#include "engine/millennium_dos_research_panel_text.hpp"
#include "engine/millennium_dos_target_preview.hpp"
#include "engine/millennium_dos_energy_number_draw.hpp"

namespace eon {

// Service $b7c7..$b839 transactionally, including inline suffixes.
[[nodiscard]] inline MillenniumDosResearchExecution render_millennium_dos_target_preview_prefix(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    const MillenniumDosPostGxSequenceCheckpoint& caller, std::uint16_t bank_segment,
    std::uint16_t driver_segment, std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchExecution out;
    out.error = "Target preview text requires the owned EGA rectangle";
    if (!caller.target_list_active || !caller.eon_owned || caller.original_execution_observed
        || !caller.generation || !caller.game_segment || caller.next_instruction != 0xb7c7
        || caller.next_target != 0x0666 || caller.ax != 0x14b
        || (initial_vga.checkpoint().current_mode != 0x0e && initial_vga.checkpoint().current_mode != 0x13)
        || initial_vga.checkpoint().generation != caller.generation
        || initial.read_dos_owned_byte(caller.game_segment, 0xda05)
            != (initial_vga.checkpoint().current_mode==0x13 ? 1 : 4)) return out;
    const auto word = [&](const NativeRuntimeMemory& mem, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo=mem.read_dos_owned_byte(caller.game_segment,static_cast<std::uint16_t>(at));
        const auto hi=mem.read_dos_owned_byte(caller.game_segment,static_cast<std::uint16_t>(at+1));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (*hi << 8U));
    };
    if (game.size()!=54391 || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    for (unsigned i=0;i<0x7d;++i)
        if (initial.read_dos_owned_byte(caller.game_segment,static_cast<std::uint16_t>(0xb7bc+i))!=game[0xb6bc+i])
            return out;
    out.error="Target preview projection is detached";
    const auto index=word(initial,0xada6), distance=word(initial,0xada4);
    if (!index || *index < 8 || *index >= 46 || !distance) return out;
    auto memory=initial;
    auto vga=initial_vga;
    const bool mcga=vga.checkpoint().current_mode==0x13;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto indexed = [&](std::uint16_t id) {
        auto step=execute_millennium_dos_research_panel_text(game,bank,driver,memory,vga,
            caller.game_segment,bank_segment,driver_segment,id,caller.generation,admitted,true);
        if (!step.accepted || !step.memory || !step.vga) { out.error="indexed "+std::to_string(id)+": "+step.error; return false; }
        memory=std::move(*step.memory); vga=std::move(*step.vga);
        for (auto& p:step.placements) placements.push_back(std::move(p));
        return true;
    };
    out.error="Target preview indexed text failed";
    for (const auto id:{std::uint16_t{0x14b},std::uint16_t{0x14c},std::uint16_t{0x14d},*index,std::uint16_t{0x14e}})
        if (!indexed(id)) return out;
    // The following decimal calls and inline suffixes share the live cursor.
    const unsigned days=*distance / 24U, years=days / 365U, rem=days % 365U, hours=*distance % 24U;
    out.error="Target preview decimal state failed";
    if (years > 99) return out;
    for (const auto [value,word_format,offset]:{std::tuple{years,true,0xb802U},
             {rem,false,0xb81aU},{hours,true,0xb82eU}}) {
        // The year branch clears BX before printing days, discarding the
        // hour remainder. It also prints days when that count is zero.
        if (offset == 0xb82e && years) continue;
        if (!value && !(offset == 0xb81a && years)) continue;
        const auto flag=memory.read_dos_owned_byte(caller.game_segment,0x06db);
        if (!flag || *flag > 2) return out;
        auto digits=format_millennium_dos_energy_decimal(static_cast<std::uint16_t>(value),*flag,true);
        // $700 starts at tens, $6f6 at hundreds. Neither emits the
        // higher decimal positions used by the full-word formatter.
        digits={};
        auto format=*flag;
        const auto place=[&](unsigned divisor) {
            const auto digit=value/divisor%10U;
            if (digit) { format=1; digits.glyphs[digits.count++]=static_cast<std::uint8_t>('0'+digit); }
            else if (format!=2) digits.glyphs[digits.count++]=static_cast<std::uint8_t>(format ? '0' : ' ');
        };
        if (!word_format) place(100);
        place(10);
        digits.glyphs[digits.count++]=static_cast<std::uint8_t>('0'+value%10U);
        if (!digits.count) return out;
        for (unsigned i=0;i<digits.count;++i) {
            // Numeric glyphs go directly through $077e, with $05c8 cleared
            // by each indexed text return.
            if (mcga) {
                const auto draw=step_millennium_dos_mcga_analysis_text(game,driver,memory,vga.checkpoint(),
                    caller.game_segment,driver_segment,1,digits.glyphs[i]);
                if (!draw.accepted || !memory.apply(draw.effects).accepted) { out.error=draw.error; return out; }
            } else {
                const auto draw=draw_millennium_dos_energy_ega_glyph(game,driver,memory,vga.checkpoint(),
                    caller.game_segment,driver_segment,digits.glyphs[i],false,std::nullopt);
                if (!draw.accepted || !memory.apply(draw.effects).accepted) { out.error=draw.error; return out; }
            }
        }
        NativeRuntimeEffectBatch reset{"target-preview-decimal-"+std::to_string(memory.revision()),true,{{
            1,{NativeRuntimeAddressSpace::dos_segmented,caller.game_segment,0x06db},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,0}}};
        if (!memory.apply(reset).accepted) return out;
        const unsigned size=offset==0xb802 ? 6U : 7U;
        auto stream=caller;
        stream.next_instruction=0x067b; stream.next_target=0x05f7;
        stream.helper_segment=caller.game_segment; stream.helper_offset=static_cast<std::uint16_t>(offset);
        stream.remaining=1;
        const auto token=std::ranges::find_if(admitted,[&](const auto& t) {
            return t.source_language=="en" && t.source_leaf=="2200AD.EXE"
                && t.source_sha256=="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
                && t.source_offset==offset-0xff && t.source_size==(offset==0xb802 ? 3U : offset==0xb81a ? 4U : 5U);
        });
        out.error="Target preview unit lacks admission";
        if (token==admitted.end()) return out;
        out.error="Target preview unit space failed";
        const auto space=advance_millennium_dos_post_gx_stream(game,stream,memory,driver,driver_segment,&vga.checkpoint());
        if (!space.accepted || space.checkpoint.helper_offset!=offset+1
            || (!space.effects.effects.empty() && !memory.apply(space.effects).accepted)) {
            out.error+=" instruction "+std::to_string(space.checkpoint.helper_offset)+" "+space.error; return out;
        }
        stream=space.checkpoint;
        const auto lo=memory.read_dos_owned_byte(driver_segment,0x20);
        const auto hi=memory.read_dos_owned_byte(driver_segment,0x21);
        const auto fl=memory.read_dos_owned_byte(driver_segment,0x688);
        const auto fh=memory.read_dos_owned_byte(driver_segment,0x689);
        const auto bl=memory.read_dos_owned_byte(driver_segment,0x68a);
        const auto bh=memory.read_dos_owned_byte(driver_segment,0x68b);
        const auto mf=memory.read_dos_owned_byte(driver_segment,0x24);
        const auto mb=memory.read_dos_owned_byte(driver_segment,0x25);
        out.error="Target preview unit cursor failed";
        if (!lo || !hi || (!mcga && (!fl || !fh || !bl || !bh)) || (mcga && (!mf || !mb))) return out;
        const auto placement=mcga
            ? capture_millennium_dos_mcga_research_text_placement(memory,*token,
                static_cast<std::uint16_t>(*lo|(*hi<<8U)),*mf,*mb)
            : capture_millennium_dos_research_text_placement(memory,driver_segment,*token,
                static_cast<std::uint16_t>(*lo|(*hi<<8U)),static_cast<std::uint16_t>(*fl|(*fh<<8U)),
                static_cast<std::uint16_t>(*bl|(*bh<<8U)));
        out.error="Target preview unit placement failed";
        if (!placement) return out;
        placements.push_back(*placement);
        for (unsigned i=1;i+1U<size;++i) {
            if (memory.read_dos_owned_byte(caller.game_segment,stream.helper_offset)!=game[offset-0x100+i]) return out;
            const auto step=advance_millennium_dos_post_gx_stream(game,stream,memory,driver,driver_segment,&vga.checkpoint());
            if (!step.accepted || step.checkpoint.helper_offset!=offset+i+1) { out.error="inline "+std::to_string(offset+i)+": "+step.error; return out; }
            if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
            stream=step.checkpoint;
        }
        if (memory.read_dos_owned_byte(caller.game_segment,stream.helper_offset)!=0) return out;
        NativeRuntimeEffectBatch finish{"target-preview-inline-"+std::to_string(memory.revision()),true,{
            {1,{NativeRuntimeAddressSpace::dos_segmented,caller.game_segment,0x05ca},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian,static_cast<std::uint16_t>(offset+size)},
            {2,{NativeRuntimeAddressSpace::dos_segmented,caller.game_segment,0x05cc},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian,caller.game_segment}}};
        if (!memory.apply(finish).accepted) return out;
    }
    if (!indexed(0x14f)) return out;
    out.accepted=true; out.error.clear(); out.memory=std::move(memory);
    out.vga=std::move(vga); out.placements=std::move(placements);
    return out;
}

} // namespace eon
