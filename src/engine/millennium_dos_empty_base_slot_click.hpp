#pragma once

#include "engine/millennium_dos_base_probe_selection.hpp"

namespace eon {

// $8cf9 selects the four-byte slot. An empty slot calls $0b76 and
// returns without changing the selected object or installing controls.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_empty_base_slot_click(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Empty base slot requires the owned hit record";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0x8cf9
        || prior.cx != 0x8cf9 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8cf9U, 0x23U}, {0x317fU, 0x40U},
             {0x0b76U, 0x27U}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto index = byte(0xda13);
    if (word(0x0112) != 4 || word(0xda20) != 0x12cc || byte(0x12e8) != 0
        || !index || *index >= 8 || word(0x75a6) != 0x317f || byte(0x75a8) != 9
        || byte(0x75a9) != static_cast<unsigned>(0x98U + *index) || word(0x75aa) != 0x8cf9
        || word(0x1354U + 4U * *index) != 0 || word(0x1356U + 4U * *index) != 0
        || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-empty-base-slot-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda24}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(0x1354U + 4U * *index)}}};
    out.checkpoint = prior; out.checkpoint.map_navigation = true;
    out.checkpoint.next_instruction = 0x8d18; out.checkpoint.next_target = 0x0b76;
    out.accepted = true; out.error.clear(); return out;
}

// $0b76 waits for release. $8d1b returns to the saved $76e9
// continuation; no object selection or recycle action is performed.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult wait_millennium_dos_empty_base_slot_click(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Empty base slot release requires owned input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8cf9
        || (prior.next_instruction != 0x8d18 && prior.next_instruction != 0x76e9)
        || prior.next_target != 0x0b76 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0x8d18U, 4U}, {0x0b76U, 0x27U}, {0x76e9U, 7U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1 || byte(0x07d8) != 0) return out;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return out;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held = mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (!held) {
        if (prior.next_instruction == 0x8d18) {
            out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76;
        } else {
            out.checkpoint.next_instruction = 0x76ec; out.checkpoint.next_target = 0x0bdf;
            out.checkpoint.status_video_segment = 0xa000;
        }
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
