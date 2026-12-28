#pragma once

#include "engine/millennium_dos_home_order_slot.hpp"

namespace eon {

// $b23b restores the command pointer and initializes the selected free slot.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
initialize_millennium_dos_home_order_slot(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Home order initialization requires an owned free slot";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation
        || prior.next_instruction != 0xb23b || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (unsigned at = 0xb23b; at < 0xb26f; ++at)
        if (byte(cs, at) != game[at - 0x100U]) return out;
    const auto pool = word(cs, 0x114), object = word(cs, 0xda2a), record = word(cs, 0xda20);
    if (!pool || !*pool || !object || *object < 4 || (*object - 4U) % 0x50U
        || (*object - 4U) / 0x50U >= 32 || !record || !*record
        || prior.dx < 0x88 || prior.ax > 0x1c || (prior.ax & 3U)
        || prior.dx != static_cast<std::uint16_t>(*record + 0x88U + prior.ax)
        || word(cs, prior.dx) != 0 || !byte(*pool, *object)
        || word(*pool, *object + 0x1aU) != 6 || !byte(*pool, *object + 0x4cU)
        || !word(*pool, *object + 0x1cU)) return out;
    const auto type = *byte(*pool, *object);
    const auto slot = prior.dx;
    if (slot > 0xfffcU) return out;
    const auto linear = [](std::uint16_t seg, unsigned at) { return static_cast<unsigned>(seg) * 16U + at; };
    const auto object_begin = linear(*pool, *object), slot_begin = linear(cs, slot);
    if (object_begin + 0x50U > 0xa0000U || slot_begin + 4U > 0xa0000U
        || (slot_begin < object_begin + 0x50U && object_begin < slot_begin + 4U)) return out;
    out.effects = {"millennium-home-slot-init-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(cs, slot, W::word, *object);
    put(cs, slot + 2U, W::word, type | 0x80U);
    // The following word at +$10 overwrites the high byte of the
    // temporary zero word at +$0f. Emit the final bytes without overlap.
    put(*pool, *object + 0x0fU, W::byte, 0);
    put(*pool, *object + 0x1aU, W::byte, 8);
    put(*pool, *object + 0x1cU, W::word, static_cast<std::uint16_t>(slot - 0x12ccU));
    put(*pool, *object + 0x10U, W::word, 45);
    put(*pool, *object + 0x12U, W::word, 0);
    out.checkpoint = prior;
    out.checkpoint.si = *object;
    out.checkpoint.ax = 45;
    out.checkpoint.cx = 0;
    out.checkpoint.next_instruction = 0xb26e;
    out.checkpoint.next_target = 0xae89;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
