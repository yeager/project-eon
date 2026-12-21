#pragma once

#include "engine/millennium_dos_colony_record.hpp"
#include "engine/millennium_dos_colony_destination.hpp"

namespace eon {

// Service selector three through $bdaa/$bce0, then resume the saved
// command object at $b5c6. The $b386 dispatch epilogue stores zero AX/BX.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
return_millennium_dos_colony_record_sound(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony sound return requires the owned command, record and queue";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0xb5c6 || prior.next_target != 0xbcf4 || prior.ax != 3
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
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
    for (const auto& [start, count] : {std::pair{0xb386U, 0x0aU}, {0xb5c6U, 0x1aU},
             {0xbcadU, 0x18U}, {0xbcc5U, 0x2fU}, {0xbcf4U, 0x38U},
             {0xbdaaU, 0x17U}, {0xbd2cU, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto old_count = word(cs, 0xda3b);
    const auto count = byte(cs, 0xda26);
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114), data = word(cs, 0x0116);
    const auto cursor = byte(cs, 0xdad7);
    if (!old_count || !*old_count || *old_count >= 28 || !count || *count != *old_count + 1U
        || !base || !pool || !*pool || !data || !*data || !cursor || *cursor > 7 || !byte(cs, 0xda41)
        || prior.si < *base || (prior.si - *base) % 0x50U || (prior.si - *base) / 0x50U >= 32
        || byte(*pool, prior.si) != 0) return out;
    const auto category = byte(*pool, prior.si + 0x0eU);
    const auto project = word(*pool, prior.si + 0x1cU);
    const auto dest = word(cs, 0x27c4U + 2U * *old_count);
    const unsigned table_at = 0x27c4U - 0x100U + 2U * *old_count;
    const auto expected = static_cast<std::uint16_t>(game[table_at] | (game[table_at + 1U] << 8U));
    if (!category || !project) return out;
    const auto destination = resolve_millennium_dos_colony_destination(game, memory, cs, *category, *project);
    if (!destination.accepted
        || !dest || *dest != expected || *dest > 0xff80U || word(cs, *dest + 2U) != *category
        || byte(cs, *dest + 0x7eU) != 1 || word(cs, *dest + 0x1aU) != 3
        || byte(cs, *dest) != destination.index
        || byte(cs, destination.row + 8U) != *count) return out;
    const unsigned counter_at = 0xdb1cU + *category - 8U;
    const auto counter = byte(cs, counter_at);
    const unsigned pointer_at = 2U * *category;
    const auto pointer = word(*data, pointer_at);
    if (!counter || !pointer || *pointer >= bank.size()
        || byte(*data, pointer_at) != bank[pointer_at] || byte(*data, pointer_at + 1U) != bank[pointer_at + 1U])
        return out;
    const unsigned object = static_cast<unsigned>(*pool) * 16U + prior.si;
    const unsigned code = static_cast<unsigned>(cs) * 16U;
    if (object + 0x50U > 0xa0000U || code + counter_at + 1U > 0x100000U
        || (object < code + counter_at + 1U && code + 0xda41U < object + 0x50U)) return out;
    std::array<std::uint8_t, 0x2a> queue{};
    for (unsigned i = 0; i < queue.size(); ++i) {
        const auto v = byte(cs, 0xda6fU + i);
        if (!v) return out;
        queue[i] = *v;
    }
    out.effects = {"millennium-colony-sound-return-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda41, W::byte, 1);
    if (*cursor < 7) put(0xdad7, W::byte, static_cast<std::uint16_t>(*cursor + 1U));
    for (unsigned i = 0; i < queue.size(); ++i) put(0xda75U + i, W::byte, queue[i]);
    put(0xda46, W::word, 2); put(0xda48, W::word, *pointer); put(0xda4a, W::word, 0x153);
    put(counter_at, W::byte, static_cast<std::uint8_t>(*counter - 1U));
    for (unsigned offset : {0x10U, 0x12U})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, *pool, prior.si + offset}, W::word,
            NativeRuntimeByteOrder::little_endian, 0});
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb38c; out.checkpoint.next_target = 0;
    out.checkpoint.ax = 0; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
