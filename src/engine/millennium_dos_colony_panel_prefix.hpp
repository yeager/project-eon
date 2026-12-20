#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// The F2 callback waits for release when fewer than two colonies are
// available. Otherwise it installs the list callback and requests row $18.
// The $4d2c rectangle and later list construction remain pending.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_colony_panel_prefix(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<std::uint8_t> returned_bl = std::nullopt) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony panel requires the owned F2 callback or mouse return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.cx != 0x71ca
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (unsigned at = 0x71ca; at < 0x71ef; ++at)
        if (byte(at) != game[at - 0x100U]) return out;
    const auto count = byte(0xda26);
    if (!count) return out;
    auto next = prior;
    if (!prior.map_navigation && prior.next_instruction == 0x76e8
        && prior.next_target == 0x71ca && !returned_bl) {
        const auto lo = byte(0x75aa), hi = byte(0x75ab);
        if (!lo || !hi || static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U)) != 0x71ca)
            return out;
        next.map_navigation = true;
        if (*count < 2) {
            next.next_instruction = 0x71d9; next.next_target = 0x09fa;
        } else {
            if (!byte(0x6f98) || !byte(0x6f99) || !byte(0x6e98)) return out;
            out.effects = {"millennium-colony-list-prefix-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6f98},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x7221},
                {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6e98},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
            next.ax = 0x18; next.next_instruction = 0x71ef; next.next_target = 0x4d2c;
        }
    } else if (prior.map_navigation && prior.next_instruction == 0x71d9
        && prior.next_target == 0x09fa && returned_bl && *count < 2) {
        if (!(*returned_bl & 1U)) {
            next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        }
    } else return out;
    out.checkpoint = next; out.accepted = true; out.error.clear();
    return out;
}

} // namespace eon
