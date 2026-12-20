#pragma once

#include "engine/millennium_dos_industry_panel_prefix.hpp"

namespace eon {

// Each return follows an independently serviced text, number, cursor or
// screen call. The $06e2 return supplies the actual BX used at $7550.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_industry_panel_detail(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<std::uint16_t> returned_bx = std::nullopt) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Industry detail requires the owned F7 service return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x7521
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned at = 0x7521; at < 0x7597; ++at)
        if (byte(at) != game[at - 0x100U]) return out;
    if (returned_bx && (prior.next_instruction != 0x7550 || prior.next_target != 0x06e2))
        return out;
    auto next = prior;
    const auto call = [&](std::uint16_t ret, std::uint16_t target) {
        next.next_instruction = ret; next.next_target = target;
    };
    if (prior.next_instruction == 0x7550 && prior.next_target == 0x06e2) {
        if (!returned_bx || !word(0x05ca)) return out;
        out.effects = {"millennium-industry-cursor-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *returned_bx}}};
        call(0x7558, 0x05ce);
    } else if (prior.next_instruction == 0x7558 && prior.next_target == 0x05ce) {
        const auto value = word(0xda27);
        if (!value) return out;
        next.ax = *value; call(0x755e, 0x06dc);
    } else if (prior.next_instruction == 0x755e && prior.next_target == 0x06dc) {
        call(0x7561, 0x05ce);
    } else if (prior.next_instruction == 0x7561 && prior.next_target == 0x05ce) {
        const auto value = byte(0xda26);
        if (!value) return out;
        next.ax = *value; call(0x7569, 0x06dc);
    } else if (prior.next_instruction == 0x7569 && prior.next_target == 0x06dc) {
        call(0x756c, 0x05ce);
    } else if (prior.next_instruction == 0x756c && prior.next_target == 0x05ce) {
        const auto value = word(0xda35);
        if (!value) return out;
        next.ax = *value; call(0x7572, 0x06dc);
    } else if (prior.next_instruction == 0x7572 && prior.next_target == 0x06dc) {
        call(0x7575, 0x05ce);
    } else if (prior.next_instruction == 0x7575 && prior.next_target == 0x05ce) {
        const auto value = word(0xda37);
        if (!value) return out;
        // $7578 pushes AX across the low-byte decimal and period calls.
        next.industry_panel_saved_word = *value;
        next.ax = static_cast<std::uint8_t>(*value); call(0x757e, 0x06dc);
    } else if (prior.next_instruction == 0x757e && prior.next_target == 0x06dc) {
        next.ax = 0x2e; call(0x7583, 0x077e);
    } else if (prior.next_instruction == 0x7583 && prior.next_target == 0x077e && prior.ax == 0x2e) {
        next.ax = static_cast<std::uint8_t>(prior.industry_panel_saved_word >> 8U);
        call(0x758b, 0x070a);
    } else if (prior.next_instruction == 0x758b && prior.next_target == 0x070a) {
        next.ax = 0x25; call(0x7590, 0x077e);
    } else if (prior.next_instruction == 0x7590 && prior.next_target == 0x077e && prior.ax == 0x25) {
        call(0x7593, 0x0b9d);
    } else if (prior.next_instruction == 0x7593 && prior.next_target == 0x0b9d) {
        call(0x7596, 0x4bf7);
    } else if (prior.next_instruction == 0x7596 && prior.next_target == 0x4bf7) {
        call(0x76e9, 0x0b76);
    } else return out;
    out.checkpoint = next; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
