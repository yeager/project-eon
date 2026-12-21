#pragma once

#include "engine/millennium_dos_colony_destination.hpp"

namespace eon {

struct MillenniumDosCommandHomeOrder {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t object = 0, record = 0;
};

// $b145 is the second command icon. Admit its state-six order for
// supported object types only after the generated icon was hit. Existing
// colonies stop at the separate $894a slot search; no slot is invented.
[[nodiscard]] inline MillenniumDosCommandHomeOrder
begin_millennium_dos_command_home_order(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosCommandHomeOrder out;
    out.error = "Home order requires the owned command icon and destination";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0xb145
        || prior.cx != 0xb145 || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0xb145U, 0x124U},
             {0x5f9aU, 76U}, {0x76cfU, 0x1aU}, {0xade5U, 16U}, {0xadacU, 9U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto selected = word(cs, 0xda2a), pool = word(cs, 0x0114);
    const auto icons = word(cs, 0x75a6);
    const auto icon_count = byte(cs, 0x75a8);
    if (word(cs, 0x0112) != 4 || !selected || *selected < 4 || (*selected - 4U) % 0x50U
        || (*selected - 4U) / 0x50U >= 32 || !pool || !*pool || !icons || *icons != 0xadb5
        || !icon_count || !*icon_count || *icon_count > 8 || word(cs, 0x75aa) != 0xb145
        || byte(cs, 0xda1e) != 7 || word(*pool, *selected + 0x1aU) != 6) return out;
    const auto type = byte(*pool, *selected);
    if (!type || (*type != 1 && *type != 6 && *type != 8)
        || !(game[0xadacU - 0x100U + *type] & 2U)) return out;
    bool hit_owned = false;
    for (unsigned i = 0; i < *icon_count; ++i)
        hit_owned |= word(cs, *icons + i * 8U + 6U) == 0xb145;
    const auto category = byte(*pool, *selected + 0x0eU);
    if (!hit_owned || !category || *category < 8 || *category >= 46
        || (*type == 6 && word(*pool, *selected + 2U) != static_cast<unsigned>(*category) << 8U))
        return out;
    const auto row = word(cs, 0x5f9aU + 2U * (*category - 8U));
    if (!row || *row < 0x12cc) return out;
    const auto destination = resolve_millennium_dos_colony_destination(
        game, memory, cs, *category, static_cast<std::uint16_t>(*row - 0x12ccU));
    const auto flag = byte(cs, *row + 8U);
    if (!destination.accepted || !flag || (*flag & 0x40U)) return out;
    out.object = *selected;
    out.effects = {"millennium-command-home-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(cs, 0xda2e, W::word, *category);
    out.checkpoint = prior; out.checkpoint.next_target = 0;
    if (!*flag || (*flag & 0x80U)) {
        put(*pool, *selected + 0x1aU, W::word, 14);
        put(*pool, *selected + 0x10U, W::word, 45);
        put(*pool, *selected + 0x12U, W::word, 0);
        put(*pool, *selected + 0x1cU, W::word, static_cast<std::uint16_t>(*row - 0x12ccU));
        out.checkpoint.next_instruction = 0xb269;
        out.checkpoint.ax = 45; out.checkpoint.cx = 0;
    } else {
        if (*flag > 28) return out;
        const auto record = word(cs, 0x27c4U + 2U * (*flag - 1U));
        if (!record || *record < 0x100 || *record > 0xff81U || !byte(cs, *record + 0x0eU)
            || (byte(cs, *record + 0x0eU) == 1 && byte(*pool, *selected + 0x4cU) == 0)
            || !byte(*pool, *selected + 0x4cU)) return out;
        out.record = *record;
        put(cs, 0xda20, W::word, *record);
        out.checkpoint.next_instruction = 0xb22e;
        out.checkpoint.next_target = 0x894a;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
