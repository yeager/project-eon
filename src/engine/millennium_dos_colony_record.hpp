#pragma once

#include "engine/millennium_dos_colony_allocation.hpp"

namespace eon {

// $b536 follows the count increment. $b53a selects the colony record
// through $27c4, copies fields from the command object and expands fifteen
// bytes from the selected $97c2 entry into words. Stop at the sound return.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
initialize_millennium_dos_colony_record(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::uint16_t owned_bx) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony record requires the owned count, command and source table";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0xb536 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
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
    for (unsigned at = 0xb509; at < 0xb5c6; ++at)
        if (byte(cs, at) != game[at - 0x100U]) return out;
    const auto count = byte(cs, 0xda26);
    const auto previous = word(cs, 0xda3b);
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114);
    if (!count || *count < 2 || *count > 28 || prior.ax != *count || previous != *count - 1U
        || !base || !pool || !*pool || prior.si < *base || (prior.si - *base) % 0x50U
        || (prior.si - *base) / 0x50U >= 32 || byte(*pool, prior.si) != 0
        || !byte(*pool, prior.si + 0x0eU)) return out;
    const auto resolved = resolve_millennium_dos_colony_destination(game, memory, cs,
        *byte(*pool, prior.si + 0x0eU),
        word(*pool, prior.si + 0x1cU).value_or(0xffffU));
    if (!resolved.accepted || resolved.row != owned_bx) return out;
    const auto index = byte(cs, owned_bx + 9U);
    const auto dest = word(cs, 0x27c4U + 2U * (*count - 1U));
    const unsigned table_at = 0x27c4U - 0x100U + 2U * (*count - 1U);
    const auto expected = static_cast<std::uint16_t>(game[table_at] | (game[table_at + 1U] << 8U));
    if (!index || *index >= 38 || byte(cs, 0x2aa6U + 0x1cU * *index + 7U) != 0x65
        || !dest || *dest != expected || *dest > 0xff80U) return out;
    const auto category = byte(*pool, prior.si + 0x0eU), value = byte(*pool, prior.si + 0x0dU);
    const auto attribute = byte(*pool, prior.si + 0x18U), flags = byte(*pool, prior.si + 0x4bU);
    const auto amount = word(cs, owned_bx + 0x0aU);
    if (!category || !value || !attribute || !flags || !amount) return out;
    const unsigned destination = static_cast<unsigned>(cs) * 16U + *dest;
    const unsigned object = static_cast<unsigned>(*pool) * 16U + prior.si;
    if (destination + 0x7fU > 0x100000U || object + 0x50U > 0x100000U
        || (destination < object + 0x50U && object < destination + 0x7fU)) return out;
    for (const auto& [start, size] : {std::pair{0xb509U, 0xbdU}, {0x27c4U, 56U},
             {static_cast<unsigned>(owned_bx), 0x0cU}, {0x97c2U + 16U * *index, 15U},
             {0xda26U, 0x16U}}) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + start;
        if (p + size > 0x100000U || (destination < p + size && p < destination + 0x7fU)) return out;
    }
    for (unsigned i = 0; i < 0x7fU; ++i) if (!byte(cs, *dest + i)) return out;
    std::array<std::uint8_t, 15> row{};
    for (unsigned i = 0; i < row.size(); ++i) {
        const auto v = byte(cs, 0x97c2U + 16U * *index + i);
        if (!v) return out;
        row[i] = *v;
    }
    out.effects = {"millennium-colony-record-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value_to_store) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value_to_store});
    };
    put(owned_bx + 8U, W::byte, *count);
    put(*dest, W::byte, *index); put(*dest + 2U, W::word, *category);
    put(*dest + 8U, W::byte, 1); put(*dest + 9U, W::byte, *attribute);
    put(*dest + 0x0aU, W::word, *flags); put(*dest + 0x0cU, W::word, 0x0808);
    put(*dest + 0x10U, W::word, *value); put(*dest + 0x16U, W::word, *amount);
    put(*dest + 0x7eU, W::byte, 1); put(*dest + 0x1aU, W::word, 3);
    put(*dest + 0x28U, W::word, 0x1e);
    for (unsigned i = 0; i < row.size(); ++i) put(*dest + 0x5eU + 2U * i, W::word, row[i]);
    out.checkpoint = prior; out.checkpoint.ax = 3;
    out.checkpoint.next_instruction = 0xb5c6; out.checkpoint.next_target = 0xbcf4;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
