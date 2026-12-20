#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $7521 checks the shared initialization guard. Each following step represents
// the return from a service that the caller must complete independently.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_industry_panel_prefix(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Industry panel requires the owned F7 caller and source";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.cx != 0x7521
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (unsigned at = 0x7521; at < 0x7550; ++at)
        if (byte(at) != game[at - 0x100U]) return out;
    auto next = prior;
    if (!prior.map_navigation && prior.next_instruction == 0x76e8 && prior.next_target == 0x7521) {
        const auto lo = byte(0xa19e), hi = byte(0xa19f);
        if (!lo || !hi) return out;
        next.map_navigation = true;
        if (*lo || *hi) {
            next.ax = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        } else {
            next.next_instruction = 0x752e; next.next_target = 0x4d2c; next.ax = 0x1d;
        }
    } else if (prior.map_navigation && prior.next_instruction == 0x752e
        && prior.next_target == 0x4d2c && prior.ax == 0x1d) {
        next.next_instruction = 0x7534; next.next_target = 0x073c; next.ax = 0x0612;
    } else if (prior.map_navigation && prior.next_instruction == 0x7534
        && prior.next_target == 0x073c && prior.ax == 0x0612) {
        next.next_instruction = 0x753a; next.next_target = 0x0666; next.ax = 0x012a;
    } else if (prior.map_navigation && prior.next_instruction == 0x753a
        && prior.next_target == 0x0666 && prior.ax == 0x012a) {
        const auto selector = byte(0xda17), lo = byte(0x05ca), hi = byte(0x05cb);
        if (!selector || !lo || !hi) return out;
        // $753f adds the selected label index. $7542 saves the text
        // cursor in BX before the second indexed text call.
        next.industry_panel_saved_bx = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        next.next_instruction = 0x754a; next.next_target = 0x0666;
        next.ax = static_cast<std::uint16_t>(0x01a2U + *selector);
    } else if (prior.map_navigation && prior.next_instruction == 0x754a
        && prior.next_target == 0x0666) {
        const auto lo = byte(0xda18), hi = byte(0xda19);
        if (!lo || !hi) return out;
        next.next_instruction = 0x7550; next.next_target = 0x06e2;
        next.ax = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    } else return out;
    out.checkpoint = next; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
