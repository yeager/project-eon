#pragma once

#include "engine/millennium_dos_status_animation_continue.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// $acfe is the conditional marker flip. With $abc4 zero it returns
// immediately. A nonzero marker requires the video operation at $ad06.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_status_animation_marker(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status animation marker requires owned $acfe and a zero marker flag";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::marker_pending
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || prior.next_instruction != 0xa40c
        || prior.next_target != 0xacfe || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xa3f2U, 0x4cU}, {0xacfeU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, start + i) != game[start - 0x100U + i])
                return out;
    if (memory.read_dos_owned_byte(prior.game_segment, 0xabc4) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0xda30) != 1) return out;
    out.checkpoint = prior; out.checkpoint.next_target = 0;
    // $acfe loaded AL=0, preserving AH from the caller.
    out.checkpoint.ax = prior.ax & 0xff00U;
    out.accepted = true; out.error.clear(); return out;
}

// After the marker return, $a40c loads the background colour and calls
// $06cf. The service remains pending until the text driver executes it.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_status_animation_tail_background(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status animation background requires owned marker return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::marker_returned
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || prior.next_instruction != 0xa40c || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 6; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, 0xa40cU + i) != game[0xa30cU + i]) return out;
    out.checkpoint = prior; out.checkpoint.ax = 1;
    out.checkpoint.next_instruction = 0xa412; out.checkpoint.next_target = 0x06cf;
    out.accepted = true; out.error.clear(); return out;
}

// $06cf/$06c3 update the game colour byte and call the owned INT $93
// driver. Neither service draws a rectangle.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_status_animation_colour(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status tail colour requires owned text driver";
    const bool background = prior.next_instruction == 0xa412 && prior.next_target == 0x06cf && prior.ax == 1
        && prior.status_animation_stage == MillenniumDosStatusAnimationStage::background_pending;
    const bool foreground = prior.next_instruction == 0xa418 && prior.next_target == 0x06c3 && prior.ax == 15
        && prior.status_animation_stage == MillenniumDosStatusAnimationStage::foreground_pending;
    if ((!background && !foreground) || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.status_update_dispatch
        || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || !driver_segment || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) {
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa40cU, 0x12U}, {0x06c3U, 0x18U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(0, 0x24c) != 0 || byte(0, 0x24d) != 0
        || byte(0, 0x24e) != static_cast<std::uint8_t>(driver_segment)
        || byte(0, 0x24f) != static_cast<std::uint8_t>(driver_segment >> 8U)) return out;
    try {
        MillenniumDosInt93TextSession session(driver, driver.size() == 1024
            ? MillenniumDosTextDriverKind::vga : MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const unsigned function = background ? 5 : 4;
        const auto handler = session.profile().handler_offsets[function];
        if (handler + 17U > driver.size()) return out;
        for (unsigned i = 0; i < 17; ++i)
            if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
        const auto colour = session.observe_call({1, driver_segment, handler,
            static_cast<std::uint8_t>(function), static_cast<std::uint8_t>(prior.ax), 0, 0, 0});
        out.effects = {"status-tail-colour-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, background ? 0x11fU : 0x11eU},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, prior.ax}}};
        for (const auto& w : colour.writes)
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, w.value});
        out.checkpoint = prior; out.checkpoint.next_target = 0;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_status_animation_tail_foreground(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status animation foreground requires background return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::background_returned
        || prior.next_instruction != 0xa412 || prior.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 6; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, 0xa412U + i) != game[0xa312U + i]) return out;
    out.checkpoint = prior; out.checkpoint.ax = 15;
    out.checkpoint.next_instruction = 0xa418; out.checkpoint.next_target = 0x06c3;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_status_animation_position(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status position requires owned foreground return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::foreground_returned
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || prior.next_instruction != 0xa418 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 6; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, 0xa418U + i) != game[0xa318U + i]) return out;
    out.checkpoint = prior; out.checkpoint.ax = 0x121e;
    out.checkpoint.next_instruction = 0xa41e; out.checkpoint.next_target = 0x073c;
    out.accepted = true; out.error.clear(); return out;
}

// $073c positions the text cursor for AX=$121e. $0741 clamps
// the row to 24 before converting the column in the selected video mode.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_status_animation_position(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status position requires owned $073c and text driver";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::position_pending
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || prior.next_instruction != 0xa41e || prior.next_target != 0x073c || prior.ax != 0x121e
        || prior.remaining || prior.stream_call_depth || !driver_segment || vga.generation != prior.generation
        || !vga.function_zero_complete || vga.original_bios_observed || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) {
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa418U, 0x20U}, {0x073cU, 0x42U}, {0x04efU, 0x4bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(0, 0x24c) != 0 || byte(0, 0x24d) != 0
        || byte(0, 0x24e) != static_cast<std::uint8_t>(driver_segment)
        || byte(0, 0x24f) != static_cast<std::uint8_t>(driver_segment >> 8U)) return out;
    if (vga.current_mode == 0x13) {
        const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga,
            prior.game_segment, driver_segment, 3, 0x121e);
        if (!step.accepted) { out.error = step.error; return out; }
        out.effects = step.effects;
    } else if (vga.current_mode == 0x0e) {
        if (driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
            || byte(prior.game_segment, 0xda05) != 4) return out;
        try {
            MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
                {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
            const auto handler = session.profile().handler_offsets[3];
            if (handler + 17U > driver.size()) return out;
            for (unsigned i = 0; i < 17; ++i)
                if (byte(driver_segment, handler + i) != driver[handler + i]) return out;
            const auto call = session.observe_call({1, driver_segment, handler, 3, 0x1e, 11580, 0, 0});
            out.effects = {"status-tail-position-" + std::to_string(memory.revision()), true, {}};
            for (const auto& w : call.writes)
                out.effects.effects.push_back({out.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                    w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, w.value});
        } catch (const std::exception& e) { out.error = e.what(); return out; }
    } else return out;
    out.effects.effects.push_back({out.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x5c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    out.checkpoint = prior; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

// $a423 reads the selected record, clamps its unsigned value at 99 and
// requests $0700. No number is rendered until that service is executed.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_status_animation_progress(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status progress requires owned position return and selected record";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::position_returned
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || prior.next_instruction != 0xa41e || prior.next_target || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (unsigned i = 0; i < 0x1a; ++i) if (byte(0xa41eU + i) != game[0xa31eU + i]) return out;
    const auto lo = byte(0xda20), hi = byte(0xda21);
    if (!lo || !hi || byte(0x5c8) != 0) return out;
    const unsigned record = *lo | (static_cast<unsigned>(*hi) << 8U);
    const auto vl = byte(record + 0x20U), vh = byte(record + 0x21U);
    if (!vl || !vh) return out;
    const auto value = static_cast<std::uint16_t>(*vl | (static_cast<unsigned>(*vh) << 8U));
    out.checkpoint = prior; out.checkpoint.si = static_cast<std::uint16_t>(record + 0x1aU);
    out.checkpoint.ax = value < 100 ? value : 99;
    out.checkpoint.next_instruction = 0xa438; out.checkpoint.next_target = 0x0700;
    out.accepted = true; out.error.clear(); return out;
}

// $a438 calls $abe6 after the progress formatter returns. Keep that
// service pending; its workspace clearing and derived table are separate.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_status_animation_table(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status table requires the owned progress number return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.status_animation_stage != MillenniumDosStatusAnimationStage::progress_returned
        || prior.status_animation_saved_increment < 3 || prior.status_animation_saved_increment > 10
        || prior.next_instruction != 0xa438 || prior.next_target || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 6; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, 0xa438U + i) != game[0xa338U + i]) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xa43b; out.checkpoint.next_target = 0xabe6;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
