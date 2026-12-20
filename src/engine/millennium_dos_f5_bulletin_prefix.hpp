#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_f4_ega_screen_save.hpp"
#include "data/sha256.hpp"

namespace eon {

// $be3c iterates eight six-byte records. Only the empty-record case
// is admitted here. Each iteration's colour and cursor are overwritten
// by the $186 prompt's initial controls before it draws any glyph.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_f5_empty_bulletin_prompt(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "F5 bulletin records require owned empty entries";
    const bool records_finished = (sequence.busy_bulletin_active || sequence.map_function_five)
        && sequence.bulletin_record_row == 8
        && sequence.bulletin_record_phase == 0;
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !(sequence.map_function_five || records_finished)
        || !sequence.map_navigation
        || sequence.next_instruction != 0xbe3c || sequence.next_target || sequence.ax != 0x15f
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t segment, std::uint16_t at) {
        return memory.read_dos_owned_byte(segment, at);
    };
    for (unsigned i = 0; i < 0x73U; ++i)
        if (byte(sequence.game_segment, static_cast<std::uint16_t>(0xbe3cU + i))
            != game[0xbd3cU + i]) return out;
    if (!records_finished && byte(sequence.game_segment, 0xdad7) != 0) return out;
    for (unsigned row = 0; !records_finished && row < 8; ++row)
        for (unsigned i = 0; i < 6; ++i) {
            const auto value = byte(sequence.game_segment, static_cast<std::uint16_t>(0xda46U + row * 6U + i));
            if (!value || (i < 2 && *value != 0)) return out;
        }
    const auto lo = byte(sequence.game_segment, 0x0116), hi = byte(sequence.game_segment, 0x0117);
    if (!lo || !hi) return out;
    const auto bank = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (!bank || byte(bank, 0x030c) != 0xef || byte(bank, 0x030d) != 0x2a
        || byte(bank, 0x2aef) != 0x10 || byte(bank, 0x2af0) != 14
        || byte(bank, 0x2af1) != 0x16 || byte(bank, 0x2af2) != 2 || byte(bank, 0x2af3) != 14) return out;
    out.checkpoint = sequence;
    out.checkpoint.f5_bulletin_prompt = true;
    out.checkpoint.bulletin_record_row = out.checkpoint.bulletin_record_phase = 0;
    out.checkpoint.ax = 0x186;
    out.checkpoint.helper_segment = bank;
    out.checkpoint.helper_offset = 0x2aef;
    out.checkpoint.remaining = 1;
    out.checkpoint.next_instruction = 0x067b;
    out.checkpoint.next_target = 0x05f7;
    out.effects = {"millennium-f5-empty-records-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    out.accepted = true; out.error.clear(); return out;
}

// $be39 calls $0666 with index $15f. Resolve only the owned pointer
// table and leave the actual stream to the native $05f7 renderer.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_f5_heading(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "F5 heading requires the owned graphics table and caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !(sequence.map_function_five || (sequence.busy_bulletin_active
            && (sequence.map_function_nine != sequence.map_function_ten))) || !sequence.map_navigation
        || sequence.next_instruction != 0xbe39 || sequence.next_target != 0x0666 || sequence.ax != 0x15f
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t segment, std::uint16_t at) {
        return memory.read_dos_owned_byte(segment, at);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t at) -> std::optional<std::uint16_t> {
        if (at == 0xffffU) return std::nullopt;
        const auto lo = byte(segment, at), hi = byte(segment, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbe34U, 8U}, {0x0666U, 28U}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(sequence.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto segment = word(sequence.game_segment, 0x0116);
    if (!segment || !*segment) return out;
    const auto offset = word(*segment, 0x02be);
    if (!offset || !byte(*segment, *offset)) return out;
    out.checkpoint = sequence;
    out.checkpoint.f5_bulletin_heading = true;
    out.checkpoint.helper_segment = *segment;
    out.checkpoint.helper_offset = *offset;
    out.checkpoint.remaining = 1;
    out.checkpoint.next_instruction = 0x067b;
    out.checkpoint.next_target = 0x05f7;
    out.effects = {"millennium-f5-heading-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, 0x05c8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    out.accepted = true; out.error.clear(); return out;
}

// $be31 returns from $4d2c before the first bulletin-panel GX call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_f5_rectangle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory, const MillenniumDosF4EgaScreenSave& save) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Bulletin rectangle requires the owned panel caller and screen save";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !(sequence.map_function_five || (sequence.busy_bulletin_active
            && (sequence.map_function_nine != sequence.map_function_ten))) || !sequence.map_navigation
        || sequence.next_instruction != 0xbe31 || sequence.next_target != 0x4d2c || sequence.ax != 0x15
        || !save.accepted || !save.bulletin_panel || save.next_instruction != 0x4d33
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 0x18U; ++i)
        if (memory.read_dos_owned_byte(sequence.game_segment, static_cast<std::uint16_t>(0xbe2eU + i))
            != game[0xbe2eU - 0x100U + i]) return out;
    const auto lo = memory.read_dos_owned_byte(sequence.game_segment, 0x010a);
    const auto hi = memory.read_dos_owned_byte(sequence.game_segment, 0x010b);
    const auto seg_lo = memory.read_dos_owned_byte(sequence.game_segment, 0x010c);
    const auto seg_hi = memory.read_dos_owned_byte(sequence.game_segment, 0x010d);
    if (!lo || !hi || !seg_lo || !seg_hi) return out;
    const auto offset = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto segment = static_cast<std::uint16_t>(*seg_lo | (static_cast<unsigned>(*seg_hi) << 8U));
    if (!segment || offset > 0x4200U) return out;
    out.checkpoint = sequence;
    out.checkpoint.f5_saved_segment = segment;
    out.checkpoint.f5_saved_offset = offset;
    out.checkpoint.ax = 0x15f;
    out.checkpoint.next_instruction = 0xbe39;
    out.checkpoint.next_target = 0x0666;
    out.accepted = true; out.error.clear(); return out;
}

// F5 opens the bulletin display through $7597 → $be28. Its first call is
// $52f9, the common status renderer. The caller must execute that renderer
// before admitting $be2b → $beaf or any later bulletin-panel operations.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_f5_bulletin(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "F5 bulletin requires the owned map dispatch and original caller";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || sequence.map_navigation || sequence.status_action_video
        || sequence.next_instruction != 0x76e8 || sequence.next_target != 0x7597 || sequence.cx != 0x7597
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x76e8U, 0x0dU}, {0x7597U, 0x0fU},
             {0xbe28U, 3U}, {0x52f9U, 0x24U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto mode = byte(0xda05);
    if (!mode || (*mode != 1 && *mode != 4)) return out;
    out.checkpoint = sequence;
    out.checkpoint.map_navigation = true;
    out.checkpoint.map_function_five = true;
    out.checkpoint.f5_bulletin_wait_phase = 0;
    out.checkpoint.f5_bulletin_heading = out.checkpoint.f5_bulletin_prompt = false;
    out.checkpoint.f5_saved_segment = out.checkpoint.f5_saved_offset = 0;
    out.checkpoint.ax = static_cast<std::uint16_t>((sequence.ax & 0xff00U) | 2U);
    out.checkpoint.next_instruction = 0xbe2b;
    out.checkpoint.next_target = 0x52f9;
    out.accepted = true; out.error.clear(); return out;
}

// $beaf returns immediately when bit 7 of $da42 is set. Otherwise it sets
// that bit and requests $d0c9 with AX=$000e. The video and subsequent screen
// save are separate operations and must complete before drawing the panel.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_f5_bulletin_panel(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "F5 bulletin panel requires the owned $beaf state";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed
        || !(sequence.map_function_five || (sequence.busy_bulletin_active
            && (sequence.map_function_nine != sequence.map_function_ten)))
        || !sequence.map_navigation
        || sequence.next_instruction != 0xbe2b || sequence.next_target != 0xbeaf
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0xbe28U, 0x10U}, {0xbeafU, 0x18U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto active = byte(0xda42);
    if (!active) return out;
    out.checkpoint = sequence;
    if (*active & 0x80U) {
        // $be2e loads AX=$15 before the following $4d2c call.
        out.checkpoint.ax = 0x15;
        out.checkpoint.next_instruction = 0xbe31;
        out.checkpoint.next_target = 0x4d2c;
    } else {
        // $beaf sets bit 7 and enters the nested $bec7–$bf2a display,
        // including its own screen save, input wait and restore. The
        // outer $be31 call cannot run until that display returns.
        out.error = "F5 bulletin initialization display is a preservation boundary";
        return out;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
