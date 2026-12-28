#pragma once

#include "engine/millennium_dos_home_order_existing.hpp"

namespace eon {

// $b26b enters the same $ae89 renderer after the slot initialization.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_existing_home_order_redraw(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Existing home redraw requires the initialized owned slot";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb26e || prior.next_target != 0xae89
        || prior.ax != 45 || prior.cx || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xb269U, 0x0fU}, {0xae89U, 0x37U}, {0x0666U, 0x1cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x114), object = word(cs, 0xda2a);
    if (word(cs, 0x112) != 4 || !pool || !*pool || !object || *object != prior.si
        || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || word(*pool, *object + 0x1aU) != 8 || word(*pool, *object + 0x10U) != 45
        || word(*pool, *object + 0x12U) != 0 || !byte(cs, 0xda39)) return out;
    const auto category = byte(*pool, *object + 0x0eU);
    if (!category || *category < 8 || *category >= 46 || !word(*pool, *object + 0x1cU)) return out;
    out.effects = {"millennium-existing-home-redraw-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda39}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, *category}}};
    out.checkpoint = prior;
    out.checkpoint.cx = static_cast<std::uint16_t>(0x0e00U | *category);
    out.checkpoint.ax = 0x3b;
    out.checkpoint.next_instruction = 0xaebd;
    out.checkpoint.next_target = 0x0666;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
