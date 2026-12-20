#pragma once

#include "engine/millennium_dos_research_secondary_selection.hpp"

namespace eon {

struct MillenniumDosSecondaryStart {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t ax = 0, return_instruction = 0, target = 0;
};

// $9fc2 follows a selected zero-progress project. The next call saves
// screen data through $4d36; its graphics work and subsequent $9dd5 call
// remain separate boundaries.
[[nodiscard]] inline MillenniumDosSecondaryStart begin_millennium_dos_secondary_event(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, const MillenniumDosSecondarySelection& selection) {
    MillenniumDosSecondaryStart out;
    out.error = "Secondary start requires the owned zero-progress selection";
    if (!generation || !cs || !selection.accepted || selection.next_instruction != 0x9fc2
        || !selection.project || selection.project > 256 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9fc2U, 0x1fU}, {0x4d36U, 0x0aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const unsigned record = 0x281bU + selection.project;
    if (word(0xda20) != 0x12cc || word(0x1300) != 0 || word(0x1302) != selection.project
        || byte(0x1306) != 0 || byte(record) != 5 || byte(record + 6U) != 0
        || !word(0x1308)) return out;
    out.effects = {"millennium-secondary-start-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda13}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 6}}};
    out.ax = 6; out.return_instruction = 0x9fcd; out.target = 0x4d36;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
