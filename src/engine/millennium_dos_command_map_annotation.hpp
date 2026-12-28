#pragma once

#include "engine/millennium_dos_home_order_mcga_presentation.hpp"
#include "engine/millennium_dos_command_map_icons.hpp"

namespace eon {

struct MillenniumDosCommandMapAnnotation {
    bool accepted=false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosF4LabelPresentation> presentation;
};

// $ae89 for the observed type-one, state-six object with no destination
// coordinates. The object name is saved game data and remains verbatim.
[[nodiscard]] inline MillenniumDosCommandMapAnnotation
render_millennium_dos_command_map_annotation(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosCommandMapAnnotation out;
    out.error="Command annotation requires the owned MCGA icon return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx!=0x6faa || prior.command_icon_phase!=8
        || prior.next_instruction!=0xafc7 || prior.next_target!=0xae89 || prior.remaining
        || vga.current_mode!=0x13 || driver.size()!=1024 || !driver_segment
        || bank.size()!=12494 || to_hex(sha256(bank))!=
            "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || !millennium_dos_command_icon_code_owned(game,initial,prior.game_segment)) return out;
    const auto byte=[&](std::uint16_t seg,unsigned at)->std::optional<std::uint8_t> {
        if(at>0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg,static_cast<std::uint16_t>(at));
    };
    const auto word=[&](std::uint16_t seg,unsigned at)->std::optional<std::uint16_t> {
        const auto lo=byte(seg,at),hi=byte(seg,at+1);
        if(!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    const auto cs=prior.game_segment;
    for(const auto& [start,count]:{std::pair{0xae89U,0xa0U},{0xafc4U,0x19U},
            {0x0666U,0x1cU},{0x05c2U,6U},{0x05f7U,27U}})
        for(unsigned i=0;i<count;++i)
            if(byte(cs,start+i)!=game[start-0x100U+i]) return out;
    const auto pool=word(cs,0x114),data=word(cs,0x116),object=word(cs,0xda2a);
    if(word(cs,0x112)!=4 || !pool || !*pool || !data || !*data || !object
        || *object!=prior.command_icon_object || *object<4 || (*object-4U)%0x50U
        || (*object-4U)/0x50U>=32 || byte(*pool,*object)!=1
        || word(*pool,*object+0x1aU)!=6 || word(*pool,*object+0x10U)!=0
        || word(*pool,*object+0x12U)!=0 || byte(*pool,*object+0x4bU)!=0
        || byte(*pool,*object+0x0eU)!=10 || byte(*pool,*object+0x0fU)!=10
        || byte(cs,0x05c8)!=0) return out;
    auto memory=initial;
    MillenniumDosF4LabelPresentation view;
    view.generation=prior.generation;
    using W=MemoryTransferElementWidth;
    const auto write=[&](std::initializer_list<std::tuple<unsigned,W,std::uint16_t>> values) {
        NativeRuntimeEffectBatch effects{"command-annotation-"+std::to_string(memory.revision()),true,{}};
        for(const auto& [at,width,value]:values)
            effects.effects.push_back({effects.effects.size()+1U,{NativeRuntimeAddressSpace::dos_segmented,cs,at},
                width,NativeRuntimeByteOrder::little_endian,value});
        return memory.apply(effects).accepted;
    };
    if(!write({{0xda39,W::byte,10}})) return out;
    const auto draw=[&](std::uint16_t segment,std::uint16_t offset,bool indexed)->bool {
        if(indexed && !write({{0x05c8,W::byte,0}})) return false;
        auto stream=prior;
        stream.next_instruction=0x067b; stream.next_target=0x05f7;
        stream.helper_segment=segment; stream.helper_offset=offset; stream.remaining=1;
        for(unsigned budget=0;budget<256;++budget) {
            const auto op=memory.read_dos_owned_byte(stream.helper_segment,stream.helper_offset);
            if(!op) return false;
            if(!*op && !stream.stream_call_depth) {
                if(stream.helper_segment!=segment) return false;
                return write({{0x05ca,W::word,static_cast<std::uint16_t>(stream.helper_offset+1U)},
                    {0x05cc,W::word,segment}});
            }
            if(stream.helper_segment==*data && *op>=0x20 && *op<0x80) {
                const auto token=std::ranges::find_if(admitted,[&](const auto& t) {
                    return t.source_language=="en" && t.source_leaf=="2200AD4.BIN"
                        && t.source_sha256=="1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                        && t.source_offset<=stream.helper_offset
                        && stream.helper_offset<t.source_offset+t.source_size && t.source_size
                        && t.source_size==t.original_text.size() && t.source_size<=40;
                });
                if(token!=admitted.end()) {
                    if(token->source_offset+token->source_size>=bank.size()
                        || !std::equal(token->original_text.begin(),token->original_text.end(),
                            bank.begin()+token->source_offset)) return false;
                    if(token->source_offset==stream.helper_offset) {
                        const auto cell=capture_millennium_dos_home_order_mcga_text(memory,vga,prior.generation,
                            cs,driver_segment,*token);
                        if(!cell) return false;
                        view.selected_text.push_back(*cell);
                    }
                } else if(*op!=' ') return false;
            }
            const auto step=advance_millennium_dos_post_gx_stream(game,stream,memory,driver,driver_segment,&vga);
            if(!step.accepted || step.checkpoint.next_instruction!=0x067b || step.checkpoint.next_target!=0x05f7
                || step.checkpoint.stream_call_depth>1) { out.error=step.error; return false; }
            if(!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return false;
            stream=step.checkpoint;
        }
        return false;
    };
    const auto indexed=[&](unsigned index) {
        if(index>0x116U) return false;
        const auto offset=word(*data,2U*index);
        if(!offset || 2U*index+1U>=bank.size()
            || *offset!=static_cast<unsigned>(bank[2U*index] | (bank[2U*index+1U]<<8U))) return false;
        return draw(*data,*offset,true);
    };
    // Calls at $aeba/$aec2, $aec8, $aed5 and the indexed
    // position, state, destination and final status calls.
    if(!indexed(0x3b) || !indexed(0x42) || !draw(cs,0xaecb,false)
        || !draw(*pool,static_cast<std::uint16_t>(*object+1U),false)
        || !indexed(0x6a) || !indexed(0x116) || !indexed(0x6b)
        || !indexed(10) || !indexed(0x6d)) {
        if(out.error=="Command annotation requires the owned MCGA icon return")
            out.error="Command annotation stream or localization boundary";
        return out;
    }
    out.checkpoint=prior; out.checkpoint.command_icon_phase=9;
    out.checkpoint.next_instruction=0xafc7; out.checkpoint.next_target=0;
    out.memory=std::move(memory); out.presentation=std::move(view);
    out.accepted=true; out.error.clear(); return out;
}

// $afc7 initializes map input, $75f3 clears the cursor text area, and
// $afd4 waits for release. $c33c takes the $ae28 bounds branch only for
// an object without the $80 flag at +$4b.
[[nodiscard]] inline MillenniumDosCommandMapAnnotation
resume_millennium_dos_command_map_annotation(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosCommandMapAnnotation out;
    out.error="Command map return requires its owned cursor and release";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx!=0x6faa || !millennium_dos_command_icon_code_owned(
            game,initial,prior.game_segment) || vga.current_mode!=0x13 || driver.size()!=1024
        || bank.size()!=12494 || to_hex(sha256(bank))!=
            "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto cs=prior.game_segment;
    const auto byte=[&](std::uint16_t seg,unsigned at)->std::optional<std::uint8_t> {
        if(at>0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg,static_cast<std::uint16_t>(at));
    };
    const auto word=[&](std::uint16_t seg,unsigned at)->std::optional<std::uint16_t> {
        const auto lo=byte(seg,at),hi=byte(seg,at+1);
        if(!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for(const auto& [start,count]:{std::pair{0xafc7U,0x16U},{0x75f3U,0x0bU},{0x0b76U,0x27U},
            {0xc33cU,0x13U},{0xae28U,0x12U},{0x0bdfU,8U},{0xd3d5U,6U}})
        for(unsigned i=0;i<count;++i)
            if(byte(cs,start+i)!=game[start-0x100U+i]) return out;
    const auto pool=word(cs,0x114), object=word(cs,0xda2a), data=word(cs,0x116);
    if(!pool || !*pool || !object || *object!=prior.command_icon_object || !data || !*data
        || byte(*pool,*object)!=1 || byte(*pool,*object+0x4bU)!=0 || byte(cs,0x07d8)!=0) return out;
    auto memory=initial;
    using W=MemoryTransferElementWidth;
    const auto write=[&](std::initializer_list<std::tuple<unsigned,W,std::uint16_t>> values) {
        NativeRuntimeEffectBatch effects{"command-map-cursor-"+std::to_string(memory.revision()),true,{}};
        for(const auto& [at,width,value]:values)
            effects.effects.push_back({effects.effects.size()+1U,{NativeRuntimeAddressSpace::dos_segmented,cs,at},
                width,NativeRuntimeByteOrder::little_endian,value});
        return memory.apply(effects).accepted;
    };
    out.checkpoint=prior;
    if(prior.command_icon_phase==9 && prior.next_instruction==0xafc7 && !prior.next_target) {
        if(!write({{0xad92,W::byte,0},{0xda1e,W::byte,7},{0x75a9,W::byte,0},
            {0x75aa,W::word,0},{0x05c8,W::byte,0}})) return out;
        const auto offset=word(*data,0x2fU*2U);
        if(!offset || *offset!=static_cast<unsigned>(bank[0x5e] | (bank[0x5f]<<8U))) return out;
        auto stream=prior;
        stream.next_instruction=0x067b; stream.next_target=0x05f7;
        stream.helper_segment=*data; stream.helper_offset=*offset; stream.remaining=1;
        bool done=false;
        for(unsigned budget=0;budget<128;++budget) {
            const auto op=memory.read_dos_owned_byte(stream.helper_segment,stream.helper_offset);
            if(!op) return out;
            if(!*op && !stream.stream_call_depth) {
                if(stream.helper_segment!=*data || !write({{0x05ca,W::word,
                    static_cast<std::uint16_t>(stream.helper_offset+1U)},{0x05cc,W::word,*data}})) return out;
                done=true; break;
            }
            const auto step=advance_millennium_dos_post_gx_stream(game,stream,memory,driver,driver_segment,&vga);
            if(!step.accepted) { out.error=step.error; return out; }
            if(!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
            stream=step.checkpoint;
        }
        if(!done) return out;
        out.checkpoint.command_icon_phase=10;
        out.checkpoint.next_instruction=0xafd7; out.checkpoint.next_target=0x0b76;
    } else if(prior.command_icon_phase==10 && prior.next_instruction==0xafd7 && prior.next_target==0x0b76) {
        const auto keyboard=byte(cs,0x07f9);
        if(!keyboard || *keyboard>1 || byte(cs,0xda1e)!=7) return out;
        bool held=false;
        if(*keyboard) {
            const auto a=byte(cs,0x2f36),b=byte(cs,0x2f23);
            if(!a || !b) return out;
            held=*a || *b;
        } else {
            if(byte(cs,0x07d9)!=1 || !mouse || mouse->buttons>3) return out;
            held=mouse->buttons!=0;
        }
        if(!held) {
            // $c33c jumps to $ae28, then $bdf returns with the cursor hidden.
            if(!write({{0x07e2,W::word,0},{0x07e4,W::word,0x26e},
                {0x07e6,W::word,0x88},{0x07e8,W::word,0xbc},{0xda1d,W::byte,0}})) return out;
            out.checkpoint.command_icon_phase=0;
            out.checkpoint.map_navigation=false;
            out.checkpoint.next_instruction=0xd3d8; out.checkpoint.next_target=0x7bcb;
        }
    } else return out;
    out.memory=std::move(memory); out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
