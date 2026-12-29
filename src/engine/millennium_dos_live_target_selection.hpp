#pragma once

#include "engine/millennium_dos_research_entry.hpp"
#include "engine/millennium_dos_object_activity.hpp"
#include "engine/millennium_dos_f4_list_navigation.hpp"

namespace eon {

// $9ebc follows cursor hide with $0b0c and $d104(2). With
// video disabled $d0c9 returns without an interrupt.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_target_list_hide(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target release checkpoint is detached";
    if (!prior.target_list_active || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0x9ec2
        || prior.next_target != 0x0b0c || !mouse || mouse->buttons
        || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    out.error = "Target release code is detached";
    for (const auto& [start, count] : {std::pair{0x9ebcU, 0x12U}, {0x0b0cU, 0x2fU},
             {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}, {0xb075U, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.error = "Target release video policy is detached";
    const auto lo = byte(0xd0c7), hi = byte(0xd0c8), policy = byte(0x122);
    if (lo != 0 || hi != 0 || !policy || byte(0x120) != 1 || byte(0x121) != 0 || byte(0x07d8) != 0
        || byte(0xda13) != 5 || byte(0xda1e) != 5) return out;
    // $d104 saves the old selector, calls $d0c9 with AX=2 and
    // returns the old selector in AX. The selector store still occurs.
    constexpr std::uint16_t selector = 2;
    out.effects = {"millennium-target-list-hide-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    for (const auto& [at, width, value] : {
             std::tuple{0x07e6U, W::word, 8U}, {0x07e8U, W::word, 0xbcU},
             {0x07e2U, W::word, 0U}, {0x07e4U, W::word, 0x270U},
             {0xd0c7U, W::word, static_cast<unsigned>(selector)}, {0xda1eU, W::byte, 0U}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb078; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

// $b06b polls the mouse; $a0d6 selects a 28-byte destination row.
// The list has 39 entries in this mode, including the final row.
[[nodiscard]] inline MillenniumDosF4ListNavigation navigate_millennium_dos_target_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs) {
    MillenniumDosF4ListNavigation out;
    out.error = "Target list requires the owned mode-five layout";
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa0d6U, 0x6eU}, {0xb06bU, 0x0aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto x = word(0x07da), y = word(0x07dc), selected = word(0x9726);
    if (byte(0xda13) != 5 || byte(0xda1e) != 5 || word(0x972a) != 0x2aa6
        || word(0x972e) != 39 || word(0x9758) != 8 || word(0x975a) != 8
        || word(0x975c) != 10 || word(0x975e) != 13 || word(0x9760) != 13
        || !x || !y || !selected || *selected > 39) return out;
    out.selected = *selected;
    out.effects = {"millennium-target-list-hover-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dy = static_cast<std::uint16_t>((*y >> 3U) - 8U);
    if (dy < 13) {
        const auto dx = static_cast<std::uint16_t>((*x >> 2U) - 8U);
        if (dx / 20U > 255) return out; // $a0fe DIV CL
        const auto index = static_cast<std::uint16_t>((dx / 20U) * 13U + dy);
        if (index >= 39) {
            out.selected = 0; out.draw_clear = true; put(0x9726, 0);
        } else if (index + 1U != *selected) {
            const auto record = static_cast<std::uint16_t>(0x2aa6U + 0x1cU * index);
            const auto graphics = word(record + 2U);
            if (!graphics || *graphics > 0x7fff) return out;
            out.selected = index + 1U; out.draw_clear = true; out.draw_record = *graphics;
            put(0x9726, out.selected); put(0x972c, record);
        }
    }
    out.accepted = true; out.error.clear(); return out;
}

// $b075 hides the cursor before this continuation. The unequal branch
// computes the destination projection and calls $b7bc. The selected
// object and row must both belong to the live game.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_target_list_choice(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Target list choice requires the owned selected row and object";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb078 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb075U, 0x33U}, {0xb0a8U, 0x18U},
             {0xb72bU, 0x91U}, {0xb62eU, 0x3cU}, {0xb85aU, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto ordinal = word(0x9726), row = word(0x972c), object = word(0xda2a), pool = word(0x0114);
    if (byte(0xda13) != 5 || byte(0xda1e) != 0 || byte(0x07d8) != 0
        || word(0x972a) != 0x2aa6 || word(0x972e) != 39 || !ordinal || !*ordinal || *ordinal > 39
        || !row || *row != 0x2aa6U + (*ordinal - 1U) * 0x1cU || !object || *object > 0xfff1
        || !pool || !*pool) return out;
    const auto target = byte(*row + 2U);
    const auto current = memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x0eU));
    const auto type = memory.read_dos_owned_byte(*pool, *object);
    if (!target || !current || !type) return out;
    if (*target == *current) {
        out.checkpoint = prior; out.checkpoint.ax = *object;
        out.checkpoint.next_instruction = 0xb0a5; out.checkpoint.next_target = 0xb88a;
        out.accepted = true; out.error.clear(); return out;
    }
    const unsigned from = *current & 0x3fU, to = *target & 0x3fU;
    if (from < 8 || from >= 46 || to < 8 || to >= 46) return out;
    const auto from_dir = byte(0xb62eU + from - 8U), to_dir = byte(0xb62eU + to - 8U);
    if (!from_dir || !to_dir) return out;
    std::uint16_t distance;
    std::optional<MillenniumDosDirectionDistance> calculation;
    if (*from_dir == *to_dir) {
        const auto a = byte(0xb66aU + from - 8U), b = byte(0xb66aU + to - 8U);
        if (!a || !b || byte(0xb66aU + from - 8U) != game[0xb56aU + from - 8U]
            || byte(0xb66aU + to - 8U) != game[0xb56aU + to - 8U]) return out;
        distance = static_cast<std::uint16_t>(*a > *b ? *a - *b : *b - *a);
    } else {
        // The helper computes the same two table vectors as $b72b.
        // Its object must be disjoint from the work area.
        calculation = millennium_dos_direction_distance(game, memory, cs, *pool, *object,
            *from_dir, *to_dir, *type);
        if (!calculation || *type == 4) return out;
        distance = calculation->distance;
    }
    const auto x = static_cast<std::uint16_t>((distance % 24U) << 8U);
    const auto y = static_cast<std::uint16_t>(distance / 24U);
    out.effects = {"millennium-target-list-choice-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (calculation) {
        for (unsigned i = 0; i < 8; ++i) put(0xad94U + 2U * i, calculation->work[i]);
        put(0x3ec9, calculation->multiply_scratch);
    }
    put(0xada6, *target); put(0xada4, distance); put(0xada8, x); put(0xadaa, y);
    out.checkpoint = prior; out.checkpoint.ax = x;
    out.checkpoint.next_instruction = 0xb0bc; out.checkpoint.next_target = 0xb7bc;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
