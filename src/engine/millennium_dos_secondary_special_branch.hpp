#pragma once

#include "engine/millennium_dos_research_secondary_selection.hpp"

namespace eon {

struct MillenniumDosSecondarySpecialBranch {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0, target = 0, ax = 0, dx = 0;
};

// $9f67 tests the canonical record at SI after $9f57 has installed the
// second slot. Types $12 and $14 may announce a message through $830f.
// The sound service and its return are separate ownership boundaries.
[[nodiscard]] inline MillenniumDosSecondarySpecialBranch
branch_millennium_dos_secondary_special(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint64_t generation, std::uint16_t cs,
    std::uint16_t instruction, std::uint16_t record) {
    MillenniumDosSecondarySpecialBranch out;
    if (!generation || !cs || instruction != 0x9f67 || record < 0x281c
        || (record - 0x281cU) % 0x1cU || (record - 0x281cU) / 0x1cU >= 23
        || game.size() != 54391 || to_hex(sha256(game))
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
    for (unsigned i = 0; i < 0x57; ++i)
        if (byte(0x9f67U + i) != game[0x9e67U + i]) return out;
    const auto type = byte(record);
    const auto base = word(0xda20);
    if (!type || (*type != 0x12 && *type != 0x14) || !base || *base > 0xffc7U
        || word(*base + 0x34U) != 0
        || word(*base + 0x36U) != record - 0x281cU + 1U) return out;
    const auto condition = byte(*base + (*type == 0x12 ? 0x1cU : 8U));
    if (!condition) return out;
    const bool announce = *type == 0x12 ? *condition != 0 : *condition >= 6;
    out.accepted = true;
    if (!announce) { out.next_instruction = 0x7fcd; return out; }
    out.ax = *type == 0x12 ? 0x6f : 0x5e;
    out.dx = *type == 0x12 ? 0x62 : 0x5f;
    out.next_instruction = 0x9fa6;
    out.target = 0x830f;
    out.effects = {"millennium-secondary-special-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda2e},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, out.dx}}};
    return out;
}

// $9fa6 clears the secondary slot only after $830f returns.
[[nodiscard]] inline MillenniumDosSecondarySpecialBranch
finish_millennium_dos_secondary_special(const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t returned_target,
    std::uint16_t instruction) {
    MillenniumDosSecondarySpecialBranch out;
    if (!generation || !cs || returned_target != 0x830f || instruction != 0x9fa6) return out;
    const auto lo = memory.read_dos_owned_byte(cs, 0xda20);
    const auto hi = memory.read_dos_owned_byte(cs, 0xda21);
    if (!lo || !hi) return out;
    const unsigned base = *lo | (static_cast<unsigned>(*hi) << 8U);
    if (!base || base > 0xffc7U) return out;
    for (unsigned at : {0xda2eU, 0xda2fU, base + 0x34U, base + 0x35U,
             base + 0x36U, base + 0x37U, base + 0x3aU, base + 0x3cU, base + 0x3dU})
        if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at))) return out;
    out.effects = {"millennium-secondary-special-return-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (unsigned offset : {0x34U, 0x36U, 0x3aU, 0x3cU})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, base + offset},
            offset == 0x3a ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0});
    out.next_instruction = 0x7fcd;
    out.accepted = true;
    return out;
}

} // namespace eon
