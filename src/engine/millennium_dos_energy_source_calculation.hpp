#pragma once

#include "engine/millennium_dos_energy_calculation.hpp"

namespace eon {

// $863c with a nonzero source uses the indexed $7bfc word and the
// selected base's $16 factor. Keep the existing source-zero path separate.
[[nodiscard]] inline MillenniumDosEnergyCalculation plan_millennium_dos_energy_source_calculation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint16_t instruction) {
    MillenniumDosEnergyCalculation out;
    out.error = "Energy source requires owned indexed table and base state";
    if (!cs || instruction != 0x863c || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x78U; ++i)
        if (byte(0x863cU + i) != game[0x853cU + i]) return out;
    const auto source = byte(0x12e5);
    if (!source || !*source) return out;
    const unsigned table = 0x7bfcU + 2U * *source;
    const auto lookup = word(table), factor = word(0x12e2);
    if (word(0xda20) != 0x12cc || !lookup || !factor || table + 1U >= game.size() + 0x100U
        || *lookup != static_cast<std::uint16_t>(game[table - 0x100U]
            | (static_cast<unsigned>(game[table - 0xffU]) << 8U))) return out;
    const auto output = static_cast<std::uint16_t>((static_cast<std::uint32_t>(*lookup) * *factor) >> 8U);
    const auto active = byte(0x12f7), progress = byte(0x1306);
    if (!active || !progress) return out;
    auto available = static_cast<std::uint16_t>(output - 7U);
    std::uint16_t prior = 0, selected = 0;
    bool clear = false;
    if (*active) {
        const auto reserved = word(0x12f4);
        if (!reserved) return out;
        if (available < *reserved) clear = true;
        else prior = *reserved;
    }
    available = static_cast<std::uint16_t>(available - prior);
    std::optional<std::uint16_t> marker;
    if (*progress < 100) {
        const auto target = word(0x1308);
        const auto first = byte(0x1300), mode = byte(0x1301);
        if (!target || !first || !mode) return out;
        if (available >= *target) selected = *target;
        if (!*first || *mode == 1) marker = available >= *target ? 0 : 0x0101;
    }
    out.writes.push_back({0x12de, output, true});
    if (clear) out.writes.push_back({0x12f7, 0, false});
    if (marker) out.writes.push_back({0x1300, *marker, true});
    out.writes.push_back({0x12e0, static_cast<std::uint16_t>(selected + prior + 7U), true});
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
