#pragma once

#include "engine/millennium_dos_command_map_return.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"

namespace eon {

struct MillenniumDosCommandMapIcons {
    bool accepted=false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

// $afba calls $5b1f for each set bit of the type-one mask. Decode and
// draw each original GX record through the existing MCGA function-six
// service. $afc4 then calls the map annotation at $ae89.
[[nodiscard]] inline MillenniumDosCommandMapIcons draw_millennium_dos_command_map_icons(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
    std::span<const std::uint8_t> driver, const MillenniumDosPostGxSequenceCheckpoint& s,
    const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
    const std::vector<MillenniumDosParagraphAllocation>& allocations,
    const MillenniumDosParagraphAllocation& scratch, std::uint16_t driver_segment,
    NativeRuntimeMemory& memory) {
    MillenniumDosCommandMapIcons out;
    out.error="Command map icons require the owned $afba loop";
    if (!s.generation || !s.game_segment || !s.eon_owned || s.original_execution_observed
        || !s.map_navigation || s.cx!=0x6faa || s.command_icon_phase!=7
        || s.next_instruction!=0xafbd || s.next_target!=0x5b1f || s.ax!=0x74
        || s.remaining || allocations.size()<=5 || !driver_segment
        || !millennium_dos_command_icon_code_owned(game,memory,s.game_segment)) return out;
    const auto byte=[&](unsigned at) { return memory.read_dos_owned_byte(s.game_segment,static_cast<std::uint16_t>(at)); };
    const auto word=[&](unsigned at)->std::optional<std::uint16_t> {
        const auto lo=byte(at),hi=byte(at+1U);
        if(!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for(const auto& [start,count]:{std::pair{0xaf71U,0x56U},{0xadacU,9U},{0x5b1fU,0x56U}})
        for(unsigned i=0;i<count;++i)
            if(byte(start+i)!=game[start-0x100U+i]) return out;
    if(byte(0xadad)!=7 || byte(0x55ae)!=0 || byte(0xda05)!=1
        || word(0x75a6)!=0xadb5 || byte(0x75a8)!=3 || word(0xda2a)!=s.command_icon_object) return out;
    // The mask $07 selects exactly $74, $75 and $76. Mode zero
    // leaves $4109 unchanged at each $5b1f call.
    for(unsigned index=0x74;index<=0x76;++index) {
        const unsigned descriptor=0x55b0U+6U*index;
        for(unsigned i=0;i<6;++i)
            if(byte(descriptor+i)!=game[descriptor-0x100U+i]) return out;
        if(word(descriptor+4U)!=0) return out;
        MillenniumDosPostGxIndexSetupCheckpoint selected;
        selected.generation=s.generation; selected.game_segment=s.game_segment;
        selected.index=static_cast<std::uint16_t>(index); selected.count=180;
        selected.scaled_offset=static_cast<std::uint16_t>(index*6U);
        const auto loaded=MillenniumDosPostGxRecordLoadEon::execute(game,gx,selected,directory,
            allocations[5].segment,allocations[5].paragraph_count,memory);
        if(!loaded.accepted) { out.error=loaded.error; return out; }
        const auto load_applied=memory.apply(loaded.effects);
        if(!load_applied.accepted) { out.error=load_applied.error; return out; }
        const auto rendered=MillenniumDosPostGxRecordRenderEon::execute(game,gx,loaded.checkpoint,
            allocations[2].segment,allocations[2].paragraph_count,allocations[3].segment,
            allocations[3].paragraph_count,memory);
        if(!rendered.accepted) { out.error=rendered.error; return out; }
        if(!rendered.checkpoint.mcga) return out;
        const auto render_applied=memory.apply(rendered.effects);
        if(!render_applied.accepted) { out.error=render_applied.error; return out; }
        const auto prepared=MillenniumDosPostGxCallerPreparationEon::execute(game,rendered.checkpoint,memory);
        if(!prepared.accepted) { out.error=prepared.error; return out; }
        const auto prep_applied=memory.apply(prepared.effects);
        if(!prep_applied.accepted) { out.error=prep_applied.error; return out; }
        try {
            const auto prefix=execute_millennium_dos_post_gx_mcga_prefix(
                game,driver,prepared.checkpoint,driver_segment,scratch,memory);
            const auto prefix_applied=memory.apply(prefix.effects);
            if(!prefix_applied.accepted) { out.error=prefix_applied.error; return out; }
            const auto caller=execute_millennium_dos_post_gx_mcga_next(game,driver,prefix,memory);
            const auto copy=execute_millennium_dos_post_gx_mcga_copy(driver,caller,memory);
            if(copy.return_ip!=0x5b85) return out;
            const auto compared=MillenniumDosPostGxEgaReturnEon::execute_game_comparison(
                game,s.generation,s.game_segment,memory);
            if(!compared.accepted || compared.checkpoint.value_changed
                || compared.checkpoint.next_instruction!=0x5b94) {
                out.error="Command map icon changed the video mode"; return out;
            }
            if(!compared.effects.effects.empty()) {
                const auto applied=memory.apply(compared.effects);
                if(!applied.accepted) { out.error=applied.error; return out; }
            }
        } catch(const std::exception& e) { out.error=e.what(); return out; }
    }
    out.checkpoint=s; out.checkpoint.command_icon_phase=8;
    out.checkpoint.next_instruction=0xafc7; out.checkpoint.next_target=0xae89;
    out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
