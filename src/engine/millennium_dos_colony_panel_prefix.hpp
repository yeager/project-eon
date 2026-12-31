#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $7220 returns through $76e9/$76ec to the $d3d5 caller. F2 has
// changed the next dispatch index to eight while retaining the caller.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_colony_panel_return(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony return lacks owned F2 caller ip=" + std::to_string(prior.next_instruction)
        + " target=" + std::to_string(prior.next_target) + " cx=" + std::to_string(prior.cx)
        + " map=" + std::to_string(prior.map_navigation);
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x71ca || prior.next_instruction != 0x76ef
        || prior.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x11U},
             {0x76cfU, 0x21U}, {0x71caU, 0x57U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) {
                out.error += " code=" + std::to_string(start + i);
                return out;
            }
    const bool listed = byte(0xda26) && *byte(0xda26) >= 2 && byte(0xda1e) == 8
        && byte(0x75bf) == 0x41 && byte(0x75c0) == 0x70;
    // $724b clears the next dispatch index before $7728 draws the
    // selected record. The saved $76e9 caller remains the F2 callback.
    const auto selected = byte(0xda1f), count = byte(0xda26);
    const auto lo = byte(0xda20), hi = byte(0xda21);
    const auto table_lo = selected ? byte(0x27c4U + 2U * *selected) : std::nullopt;
    const auto table_hi = selected ? byte(0x27c5U + 2U * *selected) : std::nullopt;
    const bool selected_return = selected && count && *selected && *selected <= *count
        && *count <= 27 && byte(0xda1e) == 0 && lo && hi && table_lo && table_hi
        && lo == table_lo && hi == table_hi;
    // The short $71d6 path returns immediately after the input wait.
    // It never executes $7218's dispatch-index store.
    const bool empty = byte(0xda26) && *byte(0xda26) < 2
        && (byte(0xda1e) == 0 || (byte(0xda1e) == 7
            && byte(0xda3a) == 0 && byte(0x75bd) == 0xdd && byte(0x75be) == 0xaf));
    if ((!empty && !listed && !selected_return) || byte(0x75aa) != 0xca || byte(0x75ab) != 0x71) {
        out.error += " state count=" + (byte(0xda26) ? std::to_string(*byte(0xda26)) : "unknown")
            + " index=" + (byte(0xda1e) ? std::to_string(*byte(0xda1e)) : "unknown")
            + " callback=" + (byte(0x75aa) && byte(0x75ab)
                ? std::to_string(*byte(0x75aa) | (*byte(0x75ab) << 8U)) : "unknown");
        return out;
    }
    if (selected_return) {
        for (const auto& [start, length] : {std::pair{0x724bU, 0x0bU}, {0x7728U, 0x62U}})
            for (unsigned i = 0; i < length; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) return out;
    }
    out.checkpoint = prior;
    out.checkpoint.map_navigation = false;
    out.checkpoint.next_instruction = 0xd3d8;
    out.checkpoint.next_target = 0x7bcb;
    out.accepted = true; out.error.clear(); return out;
}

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
    if (prior.next_instruction == 0x76e8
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
