#pragma once

#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $5af1 calls $5b04 directly, bypassing the $5b1f descriptor selection.
// The two positions share words in the source at $5ae9 and $5aed.
[[nodiscard]] inline std::optional<MillenniumDosMapHighGxGeometry>
millennium_dos_energy_gx_geometry(std::uint16_t index) {
    if (index == 0x89) return MillenniumDosMapHighGxGeometry{0, 56, 8, 112};
    if (index == 0x8a) return MillenniumDosMapHighGxGeometry{56, 72, 24, 56};
    return std::nullopt;
}

[[nodiscard]] inline bool admit_millennium_dos_energy_gx(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t index) {
    const auto geometry = millennium_dos_energy_gx_geometry(index);
    if (!geometry || !segment || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f") return false;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x5ae9U, 0x36U}, {0x5b3aU, 0x4bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return false;
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const unsigned position = index == 0x89 ? 0x5ae9U : 0x5aedU;
    if (word(position) != geometry->x || word(position + 2U) != geometry->y) return false;
    constexpr std::size_t directory = 0x4bd3c;
    const auto entry = directory + index * 12U;
    if (entry + 4U > gx.size()) return false;
    const std::uint32_t at = gx[entry] | (static_cast<std::uint32_t>(gx[entry + 1U]) << 8U)
        | (static_cast<std::uint32_t>(gx[entry + 2U]) << 16U)
        | (static_cast<std::uint32_t>(gx[entry + 3U]) << 24U);
    const auto field = [&](unsigned offset) { return static_cast<unsigned>(gx[at + offset])
        | (static_cast<unsigned>(gx[at + offset + 1U]) << 8U); };
    return at <= gx.size() - 28U && gx[at + 4U] == 2 && field(0x16) == geometry->rows
        && field(0x18) == geometry->columns;
}

} // namespace eon
