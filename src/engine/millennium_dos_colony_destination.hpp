#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosColonyDestination {
    bool accepted = false;
    std::uint16_t row = 0, flag_row = 0;
    std::uint8_t index = 0;
};

// $b19c indexes the 12-byte destination table through $5f9a. $b1e0
// stores the selected pointer minus $12cc in the command. The arrival
// path reconstructs that pointer and uses its byte at +9 as the index
// into the separate 28-byte production table at $2aa6.
[[nodiscard]] inline MillenniumDosColonyDestination
resolve_millennium_dos_colony_destination(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint8_t category,
    std::uint16_t project) {
    MillenniumDosColonyDestination out;
    if (!cs || category < 8 || category >= 46 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const unsigned at = 0x5f9aU + 2U * (category - 8U);
    const auto lo = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    const auto hi = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at + 1U));
    if (!lo || !hi || *lo != game[at - 0x100U] || *hi != game[at - 0xffU]) return out;
    const auto row = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (row < 0x12cc || static_cast<unsigned>(project) + 0x12ccU != row) return out;
    const auto index = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(row + 9U));
    if (!index || *index >= 38 || *index != game[row - 0x100U + 9U]) return out;
    out.row = row;
    out.index = *index;
    out.flag_row = static_cast<std::uint16_t>(0x2aa6U + 0x1cU * *index);
    out.accepted = true;
    return out;
}

} // namespace eon
