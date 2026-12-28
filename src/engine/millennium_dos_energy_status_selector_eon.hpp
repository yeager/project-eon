#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_sibm_sample_playback.hpp"
#include "data/sha256.hpp"

namespace eon {

// $d104 saves the selector, calls $d0c9($0001), restores it, then
// calls $d0c9 with the saved word when $0122 >= 3. A zero $0121 requests
// a video retrace and SIBM service on both calls.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_energy_status_selector(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy status selector requires owned $d104 path";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0x76e5
        || prior.next_target != 0xd104 || (prior.cx != 0x834e && prior.cx != 0x9d19 && prior.cx != 0x7f75
            && prior.cx != 0x7fb0 && prior.cx != 0x7339 && prior.cx != 0x9dcb)
        || prior.status_video_segment != 0xa000
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x76dfU, 10U}, {0xd104U, 0x24U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    const auto video_disabled = byte(0x0121), sound_policy = byte(0x0122);
    const auto saved = byte(0xd0c7);
    // $7f64 saves $010a after Research analysis. $7f75 calls
    // $d0c9(0), which preserves that word before $d104.
    const bool research_list_reentry = prior.cx == 0x9dcb && saved == 10
        && byte(0x75aa) == 0xcb && byte(0x75ab) == 0x9d;
    if (prior.cx == 0x9dcb && !research_list_reentry) return r;
    const bool research_analysis = research_list_reentry || (prior.cx == 0x7f75 && saved == 10
        && byte(0xda3a) == 0 && byte(0xda30) == 0 && byte(0xda1f) == 0
        && byte(0xda20) == 0xcc && byte(0xda21) == 0x12);
    const std::uint8_t selector = research_analysis ? 10 : prior.cx == 0x834e ? 4 : 6;
    // The map reset inherits $0106 from the completed Research panel.
    // Its caller is $7f75, independent of the still-hovered $75aa.
    if (prior.cx == 0x7f75 || prior.cx == 0x7fb0) {
        // The right-button dispatch chooses $7f75 independently of the
        // hovered action at $75aa. $7fb0 is a left-button dispatch.
        if (prior.cx == 0x7fb0 && (byte(0x75aa) != 0xb0 || byte(0x75ab) != 0x7f)) return r;
        if (prior.cx == 0x7f75)
            for (unsigned i = 0; i < 0x23U; ++i)
                if (byte(static_cast<std::uint16_t>(0x7f75U + i)) != game[0x7e75U + i]) return r;
        if (prior.cx == 0x7fb0)
            for (unsigned i = 0; i < 0x11U; ++i)
                if (byte(static_cast<std::uint16_t>(0x7fb0U + i)) != game[0x7eb0U + i]) return r;
    }
    if (prior.cx == 0x9d19 && (byte(0x75aa) != 0x19 || byte(0x75ab) != 0x9d)) return r;
    if (prior.cx == 0x7339) {
        if (byte(0x75aa) != 0x39 || byte(0x75ab) != 0x73) return r;
        for (unsigned i = 0; i < 0x48U; ++i)
            if (byte(static_cast<std::uint16_t>(0x7339U + i)) != game[0x7239U + i]) return r;
    }
    if (prior.energy_status_selector_phase || byte(0x0120) != 1 || !video_disabled || !sound_policy || *sound_policy < 3
        || byte(0x07d8) != 0 || saved != selector || byte(0xd0c8) != 1) return r;
    r.checkpoint = prior;
    if (*video_disabled) {
        r.checkpoint.ax = static_cast<std::uint16_t>(0x0100U | selector);
        r.checkpoint.next_instruction = 0x76e8;
        r.checkpoint.next_target = prior.cx;
        if (prior.cx == 0x9d19) r.checkpoint.map_navigation = true;
    } else {
        // The saved caller word remains on the guest stack while the
        // first call stores $0001 at $d0c7.
        r.effects = {"millennium-energy-status-first-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 1}}};
        // Phase 3 retains the distinct $010a return across the first retrace.
        r.checkpoint.energy_status_selector_phase = research_analysis ? 3 : 1;
        r.checkpoint.ax = 0x13;
        r.checkpoint.next_instruction = 0x0129;
        r.checkpoint.next_target = 0x91;
    }
    r.accepted = true;
    r.error.clear();
    return r;
}

// Called only after the video retrace has returned to the $cf98 SIBM
// request. Slot completion is checked independently of the caller state.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_energy_status_selector_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosSibmSamplePlayback* completed = nullptr) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Energy status selector sound requires the owned phase and SIBM slot";
    const auto phase = prior.energy_status_selector_phase;
    if (!prior.generation || !prior.game_segment || !driver_segment || !prior.eon_owned
        || prior.original_execution_observed || (prior.cx != 0x834e && prior.cx != 0x9d19 && prior.cx != 0x7f75
            && prior.cx != 0x7fb0 && prior.cx != 0x7339 && prior.cx != 0x9dcb) || prior.status_action_video
        || prior.next_instruction != 0xcf98 || prior.next_target != 0x95 || prior.ax != 0x0e
        || (phase != 1 && phase != 2 && phase != 3) || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2871 || to_hex(sha256(driver))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return r;
    const auto read = [&](std::uint16_t segment, std::uint16_t at) {
        return memory.read_dos_owned_byte(segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x76dfU, 10U}, {0xd104U, 0x24U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}, {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (read(prior.game_segment, static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < count; ++i)
            if (read(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i]) return r;
    const auto policy = read(prior.game_segment, 0x122);
    if (phase == 3 && prior.cx != 0x7f75 && prior.cx != 0x9dcb) return r;
    const std::uint8_t selector = phase == 3 || (phase == 2 && (prior.cx == 0x7f75 || prior.cx == 0x9dcb)
        && read(prior.game_segment, 0xd0c7) == 10) ? 10 : prior.cx == 0x834e ? 4 : 6;
    if (prior.cx == 0x9dcb && (read(prior.game_segment, 0x75aa) != 0xcb
        || read(prior.game_segment, 0x75ab) != 0x9d)) return r;
    if ((prior.cx == 0x9d19 || prior.cx == 0x7fb0)
        && (read(prior.game_segment, 0x75aa) != (prior.cx == 0x7fb0 ? 0xb0 : 0x19)
            || read(prior.game_segment, 0x75ab) != (prior.cx == 0x7fb0 ? 0x7f : 0x9d))) return r;
    if (prior.cx == 0x7339 && (read(prior.game_segment, 0x75aa) != 0x39
        || read(prior.game_segment, 0x75ab) != 0x73)) return r;
    if (read(prior.game_segment, 0x120) != 1 || read(prior.game_segment, 0x121) != 0
        || !policy || *policy < 3 || read(prior.game_segment, 0x7d8) != 0
        || read(prior.game_segment, 0xd0c7) != (phase != 2 ? 1 : selector)
        || read(prior.game_segment, 0xd0c8) != (phase != 2 ? 0 : 1)
        || driver[0x3c] != 0xcf || driver[0x3d] != 0x0a) return r;
    const auto enabled = read(driver_segment, 0xcd), initialized = read(driver_segment, 0x71);
    if (!enabled || !initialized) return r;
    if (*enabled && *initialized) {
        const auto lo = read(driver_segment, 0x72), hi = read(driver_segment, 0x73);
        const auto sl = read(driver_segment, 0x74), sh = read(driver_segment, 0x75);
        if (!lo || !hi || !sl || !sh) return r;
        const unsigned base = *lo | (static_cast<unsigned>(*hi) << 8U);
        // The game passes AX to SIBM at [BP+4]. $d0c9 splits AH
        // into BX and leaves AL in AX. For the $010a reset the two
        // calls therefore address slots 1 and 10.
        const unsigned slot = phase == 3 ? 1U : phase == 2 && selector == 10 ? 10U
            : phase == 1 ? 0U : 1U;
        if (base > 0xffffU - slot) return r;
        const auto active = read(static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U)),
            static_cast<std::uint16_t>(base + slot));
        if (!active) return r;
        if (*active && !(phase == 2 && completed && completed->complete() && completed->belongs_to(prior.generation, driver_segment)
            && completed->voice_index() == (selector == 10 ? 10 : 1))
            && !(phase == 3 && completed && completed->complete()
                && completed->belongs_to(prior.generation, driver_segment) && completed->voice_index() == 1)) {
            r.error = "Energy status selector requires active playback";
            return r;
        }
    }
    r.checkpoint = prior;
    if (phase == 1 || phase == 3) {
        // $d110 restores the saved selector; $d123 calls $d0c9 with it.
        r.effects = {"millennium-energy-status-second-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(0x0100U | selector)}}};
        r.checkpoint.energy_status_selector_phase = 2;
        r.checkpoint.ax = 0x13;
        r.checkpoint.next_instruction = 0x0129;
        r.checkpoint.next_target = 0x91;
    } else {
        r.checkpoint.energy_status_selector_phase = 0;
        r.checkpoint.next_instruction = 0x76e8;
        r.checkpoint.next_target = prior.cx;
        if (prior.cx == 0x9d19) r.checkpoint.map_navigation = true;
    }
    r.accepted = true;
    r.error.clear();
    return r;
}

} // namespace eon
