#pragma once

#include "engine/millennium_dos_colony_list_service.hpp"
#include "engine/millennium_dos_command_queue_list.hpp"

namespace eon {

// The F2 and F3 callbacks share the $7125 sound call and $d0c9 body.
// Validate the F2 owner before reusing the shared bounded sound service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult return_millennium_dos_colony_sound(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Colony sound lacks owned F2 callback";
    if (!prior.map_navigation || prior.cx!=0x71ca
        || memory.read_dos_owned_byte(prior.game_segment,0x6e98)!=1
        || detail::command_word(memory,prior.game_segment,0x6f98)!=0x7221) return out;
    auto shared=prior; shared.cx=0x6faa;
    out=return_millennium_dos_command_queue_sound(game,memory,shared);
    if(out.accepted) out.checkpoint.cx=prior.cx;
    return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_colony_sound(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> driver, std::uint16_t segment) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Colony sound lacks owned F2 callback";
    if (!prior.map_navigation || prior.cx!=0x71ca
        || memory.read_dos_owned_byte(prior.game_segment,0x6e98)!=1
        || detail::command_word(memory,prior.game_segment,0x6f98)!=0x7221) return out;
    auto shared=prior; shared.cx=0x6faa;
    out=finish_millennium_dos_command_queue_stop(game,memory,shared,driver,segment);
    if(out.accepted) out.checkpoint.cx=prior.cx;
    return out;
}

struct MillenniumDosColonyListInput {
    enum class Action { unchanged, preview, clear_preview, select, close } action;
    std::uint8_t index;
};

// $7256..$72b4 uses DOS mouse coordinates, one-based row arithmetic,
// and the same record-list storage populated by $7208.
[[nodiscard]] inline std::optional<MillenniumDosColonyListInput>
poll_millennium_dos_colony_list(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    MillenniumDosMouseState mouse) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x71ca || mouse.buttons > 3
        || prior.next_instruction != 0x760f || prior.next_target != 0x7256)
        return std::nullopt;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    const auto count = byte(0x6e95), selected = byte(0x6e93);
    if (!count || !selected || (*selected != 0xff && *selected >= *count)
        || !detail::colony_list_source(game, memory, cs, *count)
        || byte(0x6e98) != 1 || !byte(0x07f9) || *byte(0x07f9) > 1 || byte(0x07d9) != 1)
        return std::nullopt;
    using A = MillenniumDosColonyListInput::Action;
    if (mouse.buttons & 1U) {
        if (*selected == 0xff) return std::nullopt;
        return MillenniumDosColonyListInput{A::select, *selected};
    }
    if (mouse.buttons & 2U) return MillenniumDosColonyListInput{A::close, *selected};
    // $09fa supplies CX and DX after the owned mouse bounds service.
    unsigned index = 0xff;
    if (mouse.y >= 0x38 && mouse.x >= 4) {
        const unsigned dx = mouse.y - 0x38U;
        if (dx < 0x50U) {
            const auto one_based = static_cast<std::uint8_t>(
                ((mouse.x - 4U) / 12U) * 10U + dx / 8U + 1U);
            if (one_based < static_cast<unsigned>(*count) + 1U)
                index = static_cast<std::uint8_t>(one_based - 1U);
        }
    }
    const auto action = index == *selected ? A::unchanged
        : index == 0xff ? A::clear_preview : A::preview;
    return MillenniumDosColonyListInput{action, static_cast<std::uint8_t>(index)};
}

// $7299 clears the preview; $72b2 tail-calls $0666 for the hovered
// record. Only source-owned strings with admitted presentation are rendered.
[[nodiscard]] inline MillenniumDosCommandQueueRendered render_millennium_dos_colony_preview(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::uint8_t index,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosCommandQueueRendered out;
    out.error = "Colony preview requires the owned F2 list";
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return initial.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx != 0x71ca || prior.next_instruction != 0x729c || prior.next_target
        || byte(0x6e93) != index || !byte(0x6e95) || !*byte(0x6e95)
        || !detail::colony_list_source(game, initial, cs, *byte(0x6e95))
        || (index != 0xff && index >= *byte(0x6e95)) || bank.size() != 12494
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    for (unsigned i=0;i<0x23;++i)
        if (byte(0x7256U+i) != game[0x7156U+i]) return out;
    for (unsigned i=0;i<0x20;++i)
        if (byte(0x6e70U+i) != game[0x6d70U+i]) return out;
    const auto pool=detail::command_word(initial,cs,0x114), data=detail::command_word(initial,cs,0x116);
    if (!pool || !*pool || !data || !*data) return out;
    try {
        auto memory=initial;
        const auto stream = [&](std::uint16_t seg,std::uint16_t start,unsigned length) {
            auto s=prior; s.next_instruction=0x067b; s.next_target=0x05f7;
            s.helper_segment=seg; s.helper_offset=start; s.remaining=1;
            for(unsigned i=0;i<160;++i) {
                if (!s.stream_call_depth && s.helper_segment==seg && s.helper_offset==start+length) {
                    if (memory.read_dos_owned_byte(seg,s.helper_offset)!=0) return false;
                    using W=MemoryTransferElementWidth;
                    NativeRuntimeEffectBatch finish{"colony-preview-return-"+std::to_string(memory.revision()),true,{
                        {1,{NativeRuntimeAddressSpace::dos_segmented,cs,0x05ca},W::word,NativeRuntimeByteOrder::little_endian,
                            static_cast<std::uint16_t>(s.helper_offset+1U)},
                        {2,{NativeRuntimeAddressSpace::dos_segmented,cs,0x05cc},W::word,NativeRuntimeByteOrder::little_endian,seg}}};
                    return memory.apply(finish).accepted;
                }
                const auto step=advance_millennium_dos_post_gx_stream(game,s,memory,driver,driver_segment,&vga);
                if (!step.accepted || step.checkpoint.next_instruction!=0x067b || step.checkpoint.next_target!=0x05f7)
                    return false;
                if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return false;
                s=step.checkpoint;
            }
            return false;
        };
        if (!stream(cs,0x6e70,0x1c)) return out;
        if (index!=0xff) {
            const auto record=detail::command_word(memory,cs,0x6e99U+2U*index);
            if (!record) return out;
            const auto name=detail::command_word(memory,*pool,*record+2U);
            if (!name || static_cast<unsigned>(*name)*2U+1U>=bank.size()) return out;
            const auto start=detail::command_word(memory,*data,static_cast<unsigned>(*name)*2U);
            if (!start || *start != static_cast<unsigned>(bank[*name*2U] | (bank[*name*2U+1U]<<8U))) return out;
            unsigned end=*start;
            while(end<bank.size() && end-*start<64 && bank[end]>=0x20 && bank[end]<0x80) ++end;
            if (end>=bank.size() || bank[end] || end==*start) return out;
            const auto token=std::ranges::find_if(admitted,[&](const AdmittedGameText& t) {
                return t.source_language=="en" && t.source_leaf=="2200AD4.BIN"
                    && t.source_sha256=="1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                    && t.source_offset==*start && t.source_size==end-*start;
            });
            if (token==admitted.end()) return out;
            const auto pos=detail::command_word(memory,driver_segment,0x20);
            if (!pos) return out;
            const auto fg=memory.read_dos_owned_byte(driver_segment,0x24);
            const auto bg=memory.read_dos_owned_byte(driver_segment,0x25);
            if (vga.current_mode==0x13 && fg && bg) {
                auto placement=capture_millennium_dos_mcga_research_text_placement(memory,*token,*pos,*fg,*bg);
                if (!placement) return out;
                out.placements.push_back(*placement);
            } else return out;
            if (!stream(*data,*start,end-*start)) return out;
        }
        out.memory=std::move(memory); out.checkpoint=prior;
        out.checkpoint.next_instruction=0x760f; out.checkpoint.next_target=0x7256;
        out.accepted=true; out.error.clear(); return out;
    } catch (const std::exception&) { return out; }
}

// $7221 selects the record's name index through the $27c4 table.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult select_millennium_dos_colony(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Colony selection lacks owned record";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx!=0x71ca || prior.next_instruction!=0x7125 || prior.next_target
        || game.size()!=54391 || to_hex(sha256(game))!="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs=prior.game_segment;
    const auto index=memory.read_dos_owned_byte(cs,0x6e93), count=memory.read_dos_owned_byte(cs,0x6e95);
    if (!index || !count || *index>=*count || !detail::colony_list_source(game,memory,cs,*count)
        || detail::command_word(memory,cs,0x6f98)!=0x7221) return out;
    for(unsigned i=0;i<0x35;++i)
        if(memory.read_dos_owned_byte(cs,static_cast<std::uint16_t>(0x7221+i))!=game[0x7121+i]) return out;
    out.checkpoint=prior; out.checkpoint.next_instruction=0x723b; out.checkpoint.next_target=0x0bd7;
    out.effects={"colony-select-"+std::to_string(memory.revision()),true,{}};
    using W=MemoryTransferElementWidth;
    const auto put=[&](unsigned at,W width,std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,cs,at},width,NativeRuntimeByteOrder::little_endian,value});
    };
    put(0xda1f,W::byte,*index+1U);
    const auto row=detail::command_word(memory,cs,0x27c4U+2U*(*index+1U));
    if (!row) return out;
    put(0xda20,W::word,*row);
    out.accepted=true; out.error.clear(); return out;
}

[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch> restore_millennium_dos_colony_mcga_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::uint64_t generation, std::uint16_t segment, std::uint16_t offset, const std::string& hash) {
    if (!prior.generation || generation!=prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx!=0x71ca
        || !((prior.next_instruction==0x723e && prior.next_target==0x4bf7)
            || (prior.next_instruction==0x702f && prior.next_target==0x0bd7))
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode!=0x13
        || vga.generation!=generation || game.size()!=54391 || to_hex(sha256(game))
            !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || detail::command_word(memory,prior.game_segment,0x0107)!=0xa000
        || detail::command_word(memory,prior.game_segment,0x010a)!=offset
        || detail::command_word(memory,prior.game_segment,0x010c)!=segment
        || memory.read_dos_owned_byte(prior.game_segment,0xda05)!=1
        || memory.read_dos_owned_byte(prior.game_segment,0x07d8)!=0) return std::nullopt;
    for (const auto& [start,count] : {std::pair{0x7221U,0x35U},{0x702cU,0x15U},{0x4bf7U,0x70U},{0x0bd7U,8U}})
        for(unsigned i=0;i<count;++i)
            if(memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(start+i))
                !=game[start-0x100U+i]) return std::nullopt;
    const auto actual=fingerprint_millennium_dos_secondary_screen(memory,segment,offset);
    if(!actual || *actual!=hash) return std::nullopt;
    return copy_millennium_dos_mcga_map_screen(memory,{generation,segment,offset},true);
}

// $723e restores the aperture after the cursor hide. Mouse release and
// normal bounds are separate from the $7728 destination display.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_colony_selection_return(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error="Colony selection return lacks owned callback";
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation
        || prior.cx!=0x71ca || game.size()!=54391 || to_hex(sha256(game))
            !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start,count] : {std::pair{0x7221U,0x35U},{0x7728U,0x61U},{0x0b0cU,0x2fU}})
        for(unsigned i=0;i<count;++i)
            if(memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(start+i))
                !=game[start-0x100U+i]) return out;
    out.checkpoint=prior;
    auto& next=out.checkpoint;
    const auto at=prior.next_instruction, target=prior.next_target;
    if(at==0x723b && target==0x0bd7) { next.next_instruction=0x723e; next.next_target=0x4bf7; }
    else if(at==0x723e && target==0x4bf7) { next.next_instruction=0x7241; next.next_target=0x09fa; }
    else if(at==0x7241 && target==0x09fa) { next.next_instruction=0x7248; next.next_target=0x0b0c; }
    else if(at==0x7248 && target==0x0b0c) {
        out.effects={"colony-selection-bounds-"+std::to_string(memory.revision()),true,{{
            1,{NativeRuntimeAddressSpace::dos_segmented,prior.game_segment,0xda1e},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,0}}};
        next.next_instruction=0x7728; next.next_target=0;
    } else return out;
    out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
