#pragma once

#include "engine/millennium_dos_research_debit_animation.hpp"

namespace eon {

// $863c recalculates the available research capacity and the second
// project's status. Publish these writes before acknowledging its $8092
// return. This does not execute the later status drawing at $809a.
[[nodiscard]] inline MillenniumDosResearchResourceDebit update_millennium_dos_research_debit_status(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchDebitAnimation& animation) {
    MillenniumDosResearchResourceDebit out;
    out.error = "Research status requires the owned $863c request";
    const auto& q = animation.request;
    if (!animation.accepted || !animation.game_segment || !q.generation
        || animation.phase != MillenniumDosResearchDebitAnimationPhase::status_update
        || q.target != 0x863c || q.return_instruction != 0x8092 || q.retrace_index != 90
        || memory.revision() != q.memory_revision || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = animation.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x78U; ++i)
        if (byte(0x863cU + i) != game[0x853cU + i]) return out;
    if (word(0xda20) != 0x12cc || byte(0x1306) != 10
        || word(0x1302) != animation.project) return out;
    const auto flag = byte(0x12e5);
    if (!flag) return out;
    const auto factor = *flag ? word(0x12e2) : std::optional<std::uint16_t>{0x100};
    const unsigned table = 0x7bfcU + 2U * *flag;
    const auto lookup = word(table);
    if (!factor || !lookup || table + 1U >= game.size() + 0x100U
        || *lookup != static_cast<std::uint16_t>(game[table - 0x100U]
            | (static_cast<unsigned>(game[table - 0xffU]) << 8U))) return out;
    const auto product = static_cast<std::uint32_t>(*lookup) * *factor;
    const auto capacity = static_cast<std::uint16_t>(product >> 8U);
    auto available = static_cast<std::uint16_t>(capacity - 7U);
    const auto adjustment_flag = byte(0x12f7);
    const auto cost = word(0x1308);
    const auto active = byte(0x1300), mode = byte(0x1301);
    if (!adjustment_flag || !cost || !active || !mode) return out;
    out.effects = {"millennium-research-debit-status-" + std::to_string(q.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    std::uint16_t adjustment = 0, remaining = 0;
    if (*adjustment_flag) {
        const auto threshold = word(0x12f4);
        if (!threshold) return {};
        if (available < *threshold) put(0x12f7, W::byte, 0);
        else adjustment = *threshold;
    }
    available = static_cast<std::uint16_t>(available - adjustment);
    if (available < *cost) {
        if (!*active || *mode == 1) put(0x1300, W::word, 0x101);
    } else {
        remaining = *cost;
        if (!*active || *mode == 1) put(0x1300, W::word, 0);
    }
    put(0x12de, W::word, capacity);
    put(0x12e0, W::word, static_cast<std::uint16_t>(remaining + adjustment + 7U));
    out.next_instruction = 0x8092;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
