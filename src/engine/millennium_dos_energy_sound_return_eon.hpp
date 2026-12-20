#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_sibm_sample_playback.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/sha256.hpp"

namespace eon {

// $842b loads AX=$0104. $d0c9 saves it, then either skips video and
// sound or requests the display retrace. The latter is a separate boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_energy_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy sound requires the owned numeric return and selector";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_energy_panel
        || prior.energy_phase != 9 || prior.energy_number_stage != 8
        || prior.next_instruction != 0x842b || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x842bU, 0x11U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return r;
    const auto enabled = byte(0x0121);
    if (!enabled || byte(0x07d8) != 0 || !byte(0xd0c7) || !byte(0xd0c8)) return r;
    r.effects = {"millennium-energy-sound-save-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x0104}}};
    r.checkpoint = prior;
    r.checkpoint.ax = *enabled ? 0x0104 : 0x13;
    r.checkpoint.next_instruction = *enabled ? 0x8431 : 0x0129;
    r.checkpoint.next_target = *enabled ? 0 : 0x91;
    r.accepted = true;
    r.error.clear();
    return r;
}

// The virtual display supplies the clear/set retrace phases. This is Eon
// policy, not an observed BIOS or port trace. The caller restores AX after
// the interrupt, then $cfc7 submits selector $0e with argument $0001.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_energy_sound_retrace(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> video_driver,
    std::uint16_t video_segment, MillenniumDosVideoDriverKind kind,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, bool planet = false, bool resource = false,
    bool research = false, bool research_panel = false) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy sound retrace requires the owned video interrupt";
    if (!prior.generation || !prior.game_segment || !video_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || (research_panel ? !prior.map_research_panel
            : research ? (!prior.map_analysis_panel || !prior.analysis_research || prior.analysis_phase != 8)
            : resource ? !prior.map_resource_panel : planet ? !prior.map_planet_panel : !prior.map_energy_panel)
        || prior.next_instruction != 0x0129 || prior.next_target != 0x91 || prior.ax != 0x13
        || vga.generation != prior.generation || !vga.function_zero_complete || vga.original_bios_observed
        || vga.current_mode != (kind == MillenniumDosVideoDriverKind::mcga ? 0x13 : 0x0e)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {research_panel ? std::pair{0x7fc7U, 0x11U} : research ? std::pair{0x7f5eU, 0x11U} : resource ? std::pair{0x8222U, 0x11U}
             : planet ? std::pair{0x8506U, 0x11U} : std::pair{0x842bU, 0x11U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x0121) != 0 || byte(0x07d8) != 0
        || byte(0xd0c7) != (research_panel ? 6 : research ? 10 : resource ? 9 : planet ? 5 : 4) || byte(0xd0c8) != 1)
        return r;
    const auto matches = [&](unsigned start, unsigned count) {
        if (start + count > video_driver.size()) return false;
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(video_segment, static_cast<std::uint16_t>(start + i))
                != video_driver[start + i]) return false;
        return true;
    };
    try {
        const auto profile = parse_millennium_dos_video_driver(video_driver, kind);
        const bool mcga = kind == MillenniumDosVideoDriverKind::mcga;
        if (!matches(0x127, 3) || !matches(mcga ? 0x908 : 0xd37, mcga ? 10 : 13)) return r;
        std::optional<std::uint8_t> flag;
        if (mcga) {
            flag = memory.read_dos_owned_byte(video_segment, 0x1e5);
            if (!flag || *flag) return r;
        }
        MillenniumDosVideoFunction13InterruptSession retrace(video_driver, kind, video_segment);
        retrace.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129, prior.game_segment, 0x0202});
        retrace.observe_port_read({2, profile.function_thirteen_first_poll_address, 0x03da, 0});
        retrace.observe_port_read({3, profile.function_thirteen_second_poll_address, 0x03da, 8});
        if (mcga) retrace.observe_mcga_postlude_byte({4, 0x001a, video_segment, 0x01e5, *flag});
        retrace.execute_iret(mcga ? 5 : 4, mcga ? 0x0020 : 0x0012);
        if (!retrace.outcome()) return r;
    } catch (const std::exception&) { return r; }
    r.checkpoint = prior;
    r.checkpoint.ax = 0x0e;
    r.checkpoint.next_instruction = 0xcf98;
    r.checkpoint.next_target = 0x95;
    r.accepted = true;
    r.error.clear();
    return r;
}

// The SIBM request can finish immediately only for a disabled/uninitialized
// driver or inactive slot. Active slot 1 requires its matching completed
// Eon playback. No audio completion is synthesized here.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_energy_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosSibmSamplePlayback* completed = nullptr,
    bool planet = false, bool resource = false, bool research = false, bool research_panel = false) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy sound return requires the owned SIBM slot";
    if (!prior.generation || !prior.game_segment || !driver_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || (research_panel ? !prior.map_research_panel
            : research ? (!prior.map_analysis_panel || !prior.analysis_research || prior.analysis_phase != 8)
            : resource ? !prior.map_resource_panel : planet ? !prior.map_planet_panel : !prior.map_energy_panel)
        || prior.next_instruction != 0xcf98 || prior.next_target != 0x95 || prior.ax != 0x0e
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2871 || to_hex(sha256(driver))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return r;
    const auto read = [&](std::uint16_t seg, std::uint16_t at) {
        return memory.read_dos_owned_byte(seg, at);
    };
    for (const auto& [start, count] : {research_panel ? std::pair{0x7fc7U, 0x11U} : research ? std::pair{0x7f5eU, 0x11U} : resource ? std::pair{0x8222U, 0x11U}
             : planet ? std::pair{0x8506U, 0x11U} : std::pair{0x842bU, 0x11U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (read(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return r;
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < count; ++i)
            if (read(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i]) return r;
    if (driver[0x3c] != 0xcf || driver[0x3d] != 0x0a
        || read(prior.game_segment, 0xd0c7) != (research_panel ? 6 : research ? 10 : resource ? 9 : planet ? 5 : 4)
        || read(prior.game_segment, 0xd0c8) != 1)
        return r;
    const auto enabled = read(driver_segment, 0xcd), initialized = read(driver_segment, 0x71);
    if (!enabled || !initialized) return r;
    if (*enabled && *initialized) {
        const auto lo = read(driver_segment, 0x72), hi = read(driver_segment, 0x73);
        const auto sl = read(driver_segment, 0x74), sh = read(driver_segment, 0x75);
        if (!lo || !hi || !sl || !sh) return r;
        const auto base = static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U));
        const auto seg = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
        if (base > 0xfffeU) return r;
        const auto active = read(seg, static_cast<std::uint16_t>(base + 1U));
        if (!active) return r;
        if (*active && !(completed && completed->complete()
                && completed->belongs_to(prior.generation, driver_segment)
                && completed->voice_index() == 1)) {
            r.error = "Energy sound requires active playback";
            return r;
        }
    }
    // $d101 restores BX/CX. AX after the external interrupt is not
    // consumed before $8431, so do not claim a historical AX result.
    r.checkpoint = prior;
    r.checkpoint.next_instruction = research_panel ? 0x7fd0 : research ? 0x7f6a : resource ? 0x8228 : planet ? 0x850c : 0x8431;
    r.checkpoint.next_target = research_panel ? 0x0bd7 : 0;
    r.accepted = true;
    r.error.clear();
    return r;
}

} // namespace eon
