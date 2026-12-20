#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosResourceAssignment {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0, target = 0, ax = 0, object = 0;
};

// $c3f7 takes two BIOS clock samples. The second is read only after
// selecting an eligible object. The caller supplies both observations.
[[nodiscard]] inline MillenniumDosResourceAssignment assign_millennium_dos_resource(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint16_t first_dx, std::optional<std::uint16_t> second_dx) {
    MillenniumDosResourceAssignment out;
    out.error = "Resource assignment requires owned $c3f7 code, objects and clock samples";
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0xc3f7U, 0x6bU}, {0x7b95U, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto count = word(cs, 0xda27), base = word(cs, 0x0112), pool = word(cs, 0x0114);
    if (!count || !base || !pool || !*pool || *count > 32
        || static_cast<unsigned>(*base) + 32U * 0x50U > 0x10000U
        || static_cast<unsigned>(*pool) * 16U + *base + 32U * 0x50U > 0xa0000U) return out;
    const unsigned start = static_cast<unsigned>(*pool) * 16U + *base;
    const unsigned code = static_cast<unsigned>(cs) * 16U;
    if (code + 0xda35U > 0x100000U || (start < code + 0xda35U && code < start + 32U * 0x50U))
        return out;
    unsigned remaining = *count, wanted = (first_dx & 15U) + 1U;
    const auto finish = [&]() {
        out.next_instruction = 0x7b98; out.accepted = true; out.error.clear(); return out;
    };
    if (!remaining) return finish();
    for (unsigned i = 0; i < 32 && remaining; ++i) {
        const unsigned at = *base + i * 0x50U;
        const auto type = byte(*pool, at);
        if (!type) return out;
        if (!*type) continue;
        if (*type == 2 && !--wanted) {
            const auto state = byte(*pool, at + 0x1aU);
            const auto value = word(*pool, at + 0x16U);
            if (!state || !value) return out;
            if (*state != 12 || *value) return finish();
            if (!second_dx || !byte(*pool, at + 0x40U) || !byte(*pool, at + 0x4bU)
                || !word(cs, 0xda33)) return out;
            out.object = static_cast<std::uint16_t>(at);
            out.ax = *byte(*pool, at + 0x40U) ? 0x82 : 2;
            out.next_instruction = 0xc461; out.target = 0xbcf4;
            out.effects = {"millennium-resource-assignment-" + std::to_string(memory.revision()), true, {
                {1, {NativeRuntimeAddressSpace::dos_segmented, *pool, at + 0x4bU},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                    static_cast<std::uint16_t>(0x80U | ((static_cast<unsigned>(*second_dx) >> 8U & 15U)
                        + 1U))},
                {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda33},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                    static_cast<std::uint16_t>(at)}}};
            out.accepted = true; out.error.clear(); return out;
        }
        --remaining; // $c424 LOOP counts occupied objects.
    }
    if (!remaining) return finish();
    return out; // The original scan can exceed the owned 32-object pool.
}

} // namespace eon
