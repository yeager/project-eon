#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosSecondaryCancel {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0, next_target = 0;
};

// Right-click clears $9726 before $9ebc/$4bf7. On return $9ff1
// branches directly to $a06c, clearing the second slot and joining $7fcd.
[[nodiscard]] inline MillenniumDosSecondaryCancel cancel_millennium_dos_secondary_event(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t returned_target,
    std::uint16_t instruction) {
    MillenniumDosSecondaryCancel out;
    if (!generation || !cs || returned_target != 0x4bf7 || instruction != 0x9ff1
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x9feeU, 0x0bU}, {0xa06cU, 0x17U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x9726) != 0 || byte(0x9727) != 0 || byte(0xda20) != 0xcc
        || byte(0xda21) != 0x12 || byte(0xda1e) != 0 || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-secondary-cancel-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (const unsigned at : {0x1300U, 0x1302U, 0x1308U})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0});
    out.effects.effects.push_back({out.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1306}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0});
    out.next_instruction = 0x7fcd; out.next_target = 0x0bd7; out.accepted = true;
    return out;
}

} // namespace eon
