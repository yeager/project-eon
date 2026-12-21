#pragma once

#include "engine/millennium_dos_colony_record_return.hpp"
#include "engine/millennium_dos_colony_destination.hpp"

namespace eon {

// $b371 state $0e dispatches to $b4b3. A type-six command calls
// $9549 at $b509 before entering $b529. SI is the saved command offset.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_colony_arrival(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony arrival requires the owned state-$0e type-six command";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.research_timer_phase != 7 || prior.next_instruction != 0xb371 || prior.next_target
        || !prior.status_update_dispatch || !prior.status_update_selector_one || game.size() != 54391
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
    for (const auto& [start, count] : {std::pair{0xb371U, 0x15U}, {0xb393U, 0x1eU},
             {0xb4b3U, 0x56U}, {0x9549U, 0x31U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114), total = word(cs, 0xda27);
    if (!base || *base != 4 || !pool || !*pool || !total || !*total || *total > 32
        || prior.si < 4 || (prior.si - 4U) % 0x50U || (prior.si - 4U) / 0x50U >= 32
        || byte(*pool, prior.si) != 6 || word(*pool, prior.si + 0x1aU) != 14
        || word(cs, 0xb3af) != 0xb4b3) return out;
    const auto project = word(*pool, prior.si + 0x1cU);
    const auto kind = byte(*pool, prior.si + 0x0eU);
    if (!project || !kind) return out;
    const auto destination = resolve_millennium_dos_colony_destination(game, memory, cs, *kind, *project);
    if (!destination.accepted) return out;
    const unsigned row = destination.row;
    const auto category = destination.index;
    const unsigned flag_row = destination.flag_row;
    const unsigned index = (prior.si - 4U) / 0x50U;
    const unsigned bitmap = 0x93bbU + index / 8U;
    const auto bits = byte(cs, bitmap);
    const auto flag = byte(cs, flag_row + 7U);
    if (!bits || !(*bits & (0x80U >> (index & 7U))) || !flag) return out;
    const unsigned object = static_cast<unsigned>(*pool) * 16U + prior.si;
    if (object + 0x50U > 0xa0000U) return out;
    for (const auto& [start, count] : {std::pair{0x0112U, 4U}, {0xb371U, 0x2eU},
             {0xb4b3U, 0x56U}, {0x9549U, 0x31U}, {0x93bbU, 4U}, {0xda27U, 2U},
             {row, 0x0cU}, {flag_row, 0x1cU}}) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + start;
        if (p + count > 0x100000U || (object < p + count && p < object + 0x50U)) return out;
    }
    out.effects = {"millennium-colony-arrival-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, bitmap}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(*bits ^ (0x80U >> (index & 7U)))},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda27}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(*total - 1U)},
        {3, {NativeRuntimeAddressSpace::dos_segmented, *pool, prior.si}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0},
        {4, {NativeRuntimeAddressSpace::dos_segmented, cs, flag_row + 7U}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0x65}}};
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb529;
    out.checkpoint.next_target = 0;
    out.checkpoint.ax = static_cast<std::uint16_t>(((category * 0x1cU) & 0xff00U) | 0x65U);
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
