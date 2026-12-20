#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosEnergyWrite {
    std::uint16_t offset;
    std::uint16_t value;
    bool word;
};
struct MillenniumDosEnergyCalculation {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosEnergyWrite> writes;
};

// $863c–$86b3, initially limited to source zero. The routine updates the
// selected base record before the panel displays its numbers. Return a plan
// so the caller can commit the writes only after the whole path is owned.
[[nodiscard]] inline MillenniumDosEnergyCalculation plan_millennium_dos_energy_calculation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction) {
    MillenniumDosEnergyCalculation out;
    out.error = "Energy calculation requires owned $863c code and source-zero base state";
    if (!segment || instruction != 0x863c || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t offset) { return memory.read_dos_owned_byte(segment, offset); };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = byte(offset), hi = byte(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x78U; ++i)
        if (byte(static_cast<std::uint16_t>(0x863cU + i)) != game[0x853cU + i]) return out;
    if (word(0xda20) != 0x12cc || byte(0x12e5) != 0 || word(0x7bfc) != 10) return out;
    constexpr std::uint16_t base = 0x12cc;
    // $8643 selects CX=$100 for source zero. MUL then keeps bits 8..23.
    const std::uint16_t output = 10;
    out.writes.push_back({base + 0x12U, output, true});
    std::uint16_t available = static_cast<std::uint16_t>(output - 7U);
    const auto active = byte(base + 0x2bU);
    const auto progress = byte(base + 0x3aU);
    if (!active || !progress) return out;
    std::uint16_t prior = 0;
    bool clear_active = false;
    if (*active) {
        const auto stored = word(base + 0x28U);
        if (!stored) return out;
        if (available < *stored) clear_active = true;
        else prior = *stored;
    }
    if (clear_active) out.writes.push_back({base + 0x2bU, 0, false});
    available = static_cast<std::uint16_t>(available - prior);
    std::uint16_t selected = 0, marker = 0;
    if (*progress < 100) {
        const auto target = word(base + 0x3cU);
        const auto first = byte(base + 0x34U), second = byte(base + 0x35U);
        if (!target || !first || !second) return out;
        if (available >= *target) selected = *target;
        else marker = 0x0101;
        if (!*first || *second == 1) out.writes.push_back({base + 0x34U, marker, true});
    }
    out.writes.push_back({base + 0x14U, static_cast<std::uint16_t>(selected + prior + 7U), true});
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
