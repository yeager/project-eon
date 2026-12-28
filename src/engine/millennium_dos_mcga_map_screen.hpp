#pragma once

#include "engine/millennium_dos_map_target_screen.hpp"
#include "engine/millennium_dos_research_screen_save_host.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"

namespace eon {

// $0129 returns through the MCGA driver's INT $91 handler. The driver
// includes a post-retrace byte read at $01e5 before its IRET.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_mcga_status_retrace(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error="MCGA status retrace requires owned video and interrupt code";
    if (!prior.generation || !prior.game_segment || !segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction!=0x0129
        || prior.next_target!=0x91 || prior.ax!=0x13 || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode!=0x13 || vga.generation!=prior.generation
        || game.size()!=54391 || to_hex(sha256(game))
            !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    try {
        const auto profile=parse_millennium_dos_video_driver(driver,MillenniumDosVideoDriverKind::mcga);
        for (const auto& [start,count] : {std::pair{0x0124U,13U},{0xd0e0U,0x24U},{0xcf8fU,0x4eU}})
            for (unsigned i=0;i<count;++i)
                if (memory.read_dos_owned_byte(prior.game_segment,static_cast<std::uint16_t>(start+i))
                    !=game[start-0x100U+i]) return out;
        for (const auto& [start,count] : {std::pair{0U,0x13U},{0x58U,2U},{0x905U,10U}})
            for (unsigned i=0;i<count;++i)
                if (memory.read_dos_owned_byte(segment,static_cast<std::uint16_t>(start+i))
                    !=driver[start+i]) return out;
        const auto flag=memory.read_dos_owned_byte(segment,0x1e5);
        if (!flag || *flag) return out;
        MillenniumDosVideoFunction13InterruptSession retrace(driver,MillenniumDosVideoDriverKind::mcga,segment);
        retrace.observe_interrupt_request({1,0x0127,0x0013,0x0129,prior.game_segment,0x0202});
        retrace.observe_port_read({2,profile.function_thirteen_first_poll_address,0x03da,0});
        retrace.observe_port_read({3,profile.function_thirteen_second_poll_address,0x03da,8});
        retrace.observe_mcga_postlude_byte({4,0x001a,segment,0x01e5,*flag});
        retrace.execute_iret(5,0x0020);
        if (!retrace.outcome()) return out;
    } catch (const std::exception&) { return out; }
    out.checkpoint=prior;
    out.checkpoint.ax=prior.status_action_video?0x10:0x0e;
    const bool map_function=prior.map_function_ten || prior.map_function_nine;
    out.checkpoint.next_instruction=map_function?0xd0fe:0xcf98;
    out.checkpoint.next_target=map_function?0xcfd4:0x95;
    out.accepted=true; out.error.clear(); return out;
}

// In display mode 1, $4b70 copies $be00 consecutive bytes from
// A000:2D00. $4bf7 performs the inverse copy. No EGA plane selection
// occurs on this branch.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch> copy_millennium_dos_mcga_map_screen(
    const NativeRuntimeMemory& memory, MillenniumDosResearchSavedScreen saved, bool restore) {
    if (!saved.generation || !saved.segment || saved.offset > 0x4200U) return std::nullopt;
    NativeRuntimeEffectBatch batch{std::string(restore ? "mcga-map-restore-" : "mcga-map-save-")
        + std::to_string(saved.generation) + "-" + std::to_string(memory.revision()), true, {}};
    batch.effects.reserve(0xbe00);
    for (unsigned i=0; i<0xbe00U; ++i) {
        const auto src=restore
            ? memory.read_dos_owned_byte(saved.segment, static_cast<std::uint16_t>(saved.offset+i))
            : memory.read_dos_owned_byte(0xa000, static_cast<std::uint16_t>(0x2d00U+i));
        if (!src) return std::nullopt;
        const auto dst=restore
            ? NativeRuntimeLocation{NativeRuntimeAddressSpace::dos_segmented,0xa000,0x2d00U+i}
            : NativeRuntimeLocation{NativeRuntimeAddressSpace::dos_segmented,saved.segment,saved.offset+i};
        batch.effects.push_back({i+1U,dst,MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,*src});
    }
    return batch;
}

[[nodiscard]] inline MillenniumDosResearchScreenSaveReceipt save_millennium_dos_mcga_research_screen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosResearchScreenSaveReceipt out;
    out.error="MCGA screen save requires the owned $b060 call and linear aperture";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.ax != 5
        || prior.next_instruction != 0xb060 || prior.next_target != 0x4d2c
        || !vga.function_zero_complete || vga.current_mode != 0x13 || vga.original_bios_observed
        || vga.generation != prior.generation || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte=[&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment,at); };
    const auto word=[&](std::uint16_t at)->std::optional<std::uint16_t> {
        const auto lo=byte(at), hi=byte(static_cast<std::uint16_t>(at+1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {std::pair{0xb055U,0x16U},{0x4d2cU,0x0aU},
             {0x0bd7U,8U},{0x4b70U,0x4eU}})
        for (unsigned i=0;i<count;++i)
            if (byte(static_cast<std::uint16_t>(start+i)) != game[start-0x100U+i]) return out;
    const auto offset=word(0x010a), segment=word(0x010c);
    if (!offset || !segment || !*segment || *offset > 0x4200U || word(0x0107) != 0xa000
        || byte(0xda05) != 1 || byte(0xda13) != 5 || byte(0x07d8) != 0) return out;
    const auto physical=static_cast<std::uint32_t>(*segment)*16U+*offset;
    const auto code=static_cast<std::uint32_t>(prior.game_segment)*16U;
    if (physical+0xbe00U > 0xa0000U || (physical < code+0x10000U && physical+0xbe00U > code)) return out;
    const MillenniumDosResearchSavedScreen saved{prior.generation,*segment,*offset};
    const auto copy=copy_millennium_dos_mcga_map_screen(memory,saved,false);
    if (!copy) return out;
    auto scratch=memory;
    if (!scratch.apply(*copy).accepted) return out;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(0xbe00);
    for (unsigned i=0;i<0xbe00U;++i) {
        const auto b=scratch.read_dos_owned_byte(*segment,static_cast<std::uint16_t>(*offset+i));
        if (!b) return out;
        bytes.push_back(*b);
    }
    out.sha256=to_hex(sha256(bytes)); out.saved=saved; out.checkpoint=prior;
    out.checkpoint.next_instruction=0x4d33; out.checkpoint.next_target=0;
    memory=std::move(scratch);
    out.accepted=true; out.error.clear(); return out;
}

// $be2e calls $4d2c for the busy bulletin. Its $4b70 subcall
// saves the same linear aperture before any rectangle drawing.
[[nodiscard]] inline MillenniumDosResearchScreenSaveReceipt save_millennium_dos_mcga_busy_bulletin_screen(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosResearchScreenSaveReceipt out;
    out.error="MCGA bulletin save requires the owned $be31 caller and linear aperture";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.busy_bulletin_active || prior.ax!=0x15
        || prior.next_instruction!=0xbe31 || prior.next_target!=0x4d2c
        || !vga.function_zero_complete || vga.current_mode!=0x13 || vga.original_bios_observed
        || vga.generation!=prior.generation || game.size()!=54391 || to_hex(sha256(game))
            !="427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte=[&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment,at); };
    const auto word=[&](std::uint16_t at)->std::optional<std::uint16_t> {
        const auto lo=byte(at), hi=byte(static_cast<std::uint16_t>(at+1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {std::pair{0xbe2eU,6U},{0x4d2cU,10U},
             {0x0bd7U,8U},{0x4b70U,0x4eU},{0x4bbeU,0x1fU}})
        for (unsigned i=0;i<count;++i)
            if (byte(static_cast<std::uint16_t>(start+i))!=game[start-0x100U+i]) return out;
    const auto offset=word(0x010a), segment=word(0x010c);
    if (!offset || !segment || !*segment || *offset>0x4200U || word(0x0107)!=0xa000
        || byte(0xda05)!=1 || byte(0x07d8)!=0) return out;
    const auto physical=static_cast<std::uint32_t>(*segment)*16U+*offset;
    const auto code=static_cast<std::uint32_t>(prior.game_segment)*16U;
    if (physical+0xbe00U>0xa0000U || (physical<code+0x10000U && physical+0xbe00U>code)) return out;
    const MillenniumDosResearchSavedScreen saved{prior.generation,*segment,*offset};
    const auto copy=copy_millennium_dos_mcga_map_screen(memory,saved,false);
    if (!copy) return out;
    auto scratch=memory;
    if (!scratch.apply(*copy).accepted) return out;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(0xbe00);
    for (unsigned i=0;i<0xbe00U;++i) {
        const auto value=scratch.read_dos_owned_byte(*segment,static_cast<std::uint16_t>(*offset+i));
        if (!value) return out;
        bytes.push_back(*value);
    }
    out.sha256=to_hex(sha256(bytes)); out.saved=saved; out.checkpoint=prior;
    out.checkpoint.next_instruction=0x4d33; out.checkpoint.next_target=0;
    memory=std::move(scratch);
    out.accepted=true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_mcga_map_target_screen(
    std::span<const std::uint8_t> game, const MillenniumDosMapTargetStack& stack,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    MillenniumDosResearchSavedScreen saved) {
    MillenniumDosF4EgaScreenRestore out;
    out.error="MCGA target restore requires the owned callback frame and saved linear screen";
    const auto& prior=stack.checkpoint();
    const auto words=stack.words();
    if (words.size()!=3 || words[0]!=0xd3d8 || words[1]!=0x76e9 || words[2]!=0
        || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction!=0xb88e || prior.next_target!=0x4bf7
        || saved.generation!=prior.generation || !saved.segment || saved.offset>0x4200U
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode!=0x13
        || vga.generation!=prior.generation || game.size()!=54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte=[&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment,at); };
    const auto word=[&](std::uint16_t at)->std::optional<std::uint16_t> {
        const auto lo=byte(at), hi=byte(static_cast<std::uint16_t>(at+1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi)<<8U));
    };
    for (const auto& [start,count] : {std::pair{0xb886U,0x2eU},{0x4bf7U,0x70U},{0x0bd7U,8U}})
        for (unsigned i=0;i<count;++i)
            if (byte(static_cast<std::uint16_t>(start+i)) != game[start-0x100U+i]) return out;
    if (word(0x0107)!=0xa000 || word(0x010a)!=saved.offset || word(0x010c)!=saved.segment
        || byte(0xda05)!=1 || !millennium_dos_target_context_owned(game,prior,memory)
        || (byte(0xda1e)!=0 && !millennium_dos_target_map_alias_owned(game,prior,memory))
        || byte(0x07d8)!=0) return out;
    const auto physical=static_cast<std::uint32_t>(saved.segment)*16U+saved.offset;
    const auto code=static_cast<std::uint32_t>(prior.game_segment)*16U;
    if (physical+0xbe00U>0xa0000U || (physical<code+0x10000U && physical+0xbe00U>code)) return out;
    auto copy=copy_millennium_dos_mcga_map_screen(memory,saved,true);
    if (!copy) return out;
    out.effects=std::move(*copy); out.next_instruction=0xb891;
    out.accepted=true; out.error.clear(); return out;
}

} // namespace eon
