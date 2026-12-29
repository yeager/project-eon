#pragma once

#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"

namespace eon {

// Each target is a real service request. The caller must service it and
// commit its effects before supplying the corresponding return.
struct MillenniumDosResearchPanelCall {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t target = 0, argument = 0, return_instruction = 0, count = 0;
};

[[nodiscard]] inline MillenniumDosResearchPanelCall advance_millennium_dos_research_panel(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs,
    const MillenniumDosResearchPanelCall& previous, std::uint16_t returned_target,
    std::uint16_t return_instruction) {
    MillenniumDosResearchPanelCall out;
    if (!cs || !previous.accepted || previous.target != returned_target
        || previous.return_instruction != return_instruction || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7fb0U, 0x6fU}, {0x863cU, 0x78U},
             {0x7c20U, 0x0cU}, {0x300fU, 0x38U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    // The panel prefix does not read the secondary-list selector $da13.
    if (word(0xda20) != 0x12cc) return out;
    out.effects = {"millennium-research-panel-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    if (return_instruction == 0x7fb6 && returned_target == 0x5b1f && previous.argument == 0x6e) {
        put(0x75a8, W::byte, 2); put(0x75a6, W::word, 0x312f);
        out.target = 0x0666; out.argument = 0xd6; out.return_instruction = 0x7fc7;
    } else if (return_instruction == 0x7fc7 && returned_target == 0x0666 && previous.argument == 0xd6) {
        if (byte(0x75a8) != 2 || word(0x75a6) != 0x312f) return {};
        out.target = 0xd0c9; out.argument = 0x106; out.return_instruction = 0x7fcd;
    } else if (return_instruction == 0x7fcd && returned_target == 0xd0c9 && previous.argument == 0x106) {
        if (byte(0x75a8) != 2 || word(0x75a6) != 0x312f) return {};
        out.target = 0x0bd7; out.return_instruction = 0x7fd0;
    } else if (return_instruction == 0x7fd0 && returned_target == 0x0bd7) {
        const auto flag = byte(0x12e5);
        if (byte(0x07d8) != 0 || !flag) return {};
        const auto lookup = word(0x7bfcU + 2U * *flag);
        const auto factor = *flag ? word(0x12e2) : std::optional<std::uint16_t>{0x100};
        if (!lookup || !factor) return {};
        const unsigned table = 0x7bfcU + 2U * *flag;
        if (*lookup != static_cast<std::uint16_t>(game[table - 0x100U]
                | (static_cast<unsigned>(game[table - 0xffU]) << 8U))) return {};
        const auto product = static_cast<std::uint32_t>(*lookup) * *factor;
        const auto value = static_cast<std::uint16_t>(product >> 8U);
        auto available = static_cast<std::uint16_t>(value - 7U);
        const auto flag2 = byte(0x12f7), progress = byte(0x1306);
        if (!flag2 || !progress) return {};
        std::uint16_t adjustment = 0;
        if (*flag2) {
            const auto threshold = word(0x12f4);
            if (!threshold) return {};
            if (available < *threshold) put(0x12f7, W::byte, 0);
            else adjustment = *threshold;
        }
        available = static_cast<std::uint16_t>(available - adjustment);
        std::uint16_t remaining = 0;
        if (*progress < 100) {
            const auto cost = word(0x1308);
            const auto active = byte(0x1300), mode = byte(0x1301);
            if (!cost || !active || !mode) return {};
            if (available < *cost) {
                if (!*active || *mode == 1) put(0x1300, W::word, 0x101);
            } else {
                remaining = *cost;
                if (!*active || *mode == 1) put(0x1300, W::word, 0);
            }
        }
        put(0x12de, W::word, value);
        put(0x12e0, W::word, static_cast<std::uint16_t>(remaining + adjustment + 7U));
        out.target = 0x4c89; out.argument = 7; out.return_instruction = 0x7fd9;
    } else if (return_instruction == 0x7fd9 && returned_target == 0x4c89 && previous.argument == 7) {
        put(0x7c13, W::word, 0x1615); put(0x7c16, W::byte, 0x0c);
        out.target = 0x06a6; out.argument = 0x1615; out.return_instruction = 0x7fea; out.count = 14;
    } else if (return_instruction == 0x7fea && returned_target == 0x06a6 && previous.argument == 0x1615) {
        if (byte(0x7c12) != 0x16) return {};
        out.target = 0x05e9; out.argument = 0x7c12; out.return_instruction = 0x7ff0;
    } else if (return_instruction == 0x7ff0 && returned_target == 0x05e9 && previous.argument == 0x7c12) {
        // $7ff0 selects the second slot at $da20+$34. $7c20 leaves BX
        // unchanged for AX=0; otherwise it resolves the slot's project.
        const auto project = word(0x1302);
        if (!project) return {};
        std::uint16_t graphics = 0xbf;
        if (*project) {
            if ((*project - 1U) % 0x1cU || (*project - 1U) / 0x1cU >= 23) return {};
            const unsigned record = 0x281bU + *project;
            const auto g = word(record + 2U), position = word(record + 4U);
            if (!g || !position) return {};
            graphics = *g;
            put(0x7bfa, W::word, static_cast<std::uint16_t>(*position + 1U));
        } else put(0x7bfa, W::word, 0);
        out.target = 0x0666; out.argument = graphics; out.return_instruction = 0x801f;
    } else return {};
    out.accepted = true;
    return out;
}

// $76d7 dispatches the saved map callback after hiding the cursor.
[[nodiscard]] inline MillenniumDosResearchPanelCall begin_millennium_dos_research_panel(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::uint16_t entry, std::uint16_t caller_return) {
    MillenniumDosResearchPanelCall out;
    if (!cs || entry != 0x7fb0 || caller_return != 0x76e9 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (unsigned i = 0; i < 0x1dU; ++i)
        if (byte(static_cast<std::uint16_t>(0x7fb0U + i)) != game[0x7eb0U + i]) return out;
    for (unsigned i = 0; i < 8; ++i)
        if (byte(static_cast<std::uint16_t>(0x303fU + i)) != game[0x2f3fU + i]) return out;
    // The map's primary hit table remains separate from the panel's secondary
    // table. Returning from $8142 leaves the latter installed until $7728.
    const bool map_table = byte(0x75a8) == 7 && byte(0x75a6) == 0x0f && byte(0x75a7) == 0x30;
    const bool panel_table = byte(0x75a8) == 2 && byte(0x75a6) == 0x2f && byte(0x75a7) == 0x31;
    if ((!map_table && !panel_table)
        || byte(0x75a9) != 0xa6 || byte(0x75aa) != 0xb0 || byte(0x75ab) != 0x7f
        || byte(0xda13) != 0 || byte(0xda1e) != 0 || byte(0x07d8) != 0) return out;
    out.accepted = true; out.target = 0x5b1f; out.argument = 0x6e; out.return_instruction = 0x7fb6;
    return out;
}

} // namespace eon
