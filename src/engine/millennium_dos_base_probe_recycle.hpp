#pragma once

#include "engine/millennium_dos_base_probe_selection.hpp"
#include <bit>

namespace eon {

// $9252 accepts an idle, owned docked probe. The dialog's graphics and
// screen save are independent services before $92a1 installs its hit list.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
begin_millennium_dos_base_probe_recycle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Probe recycling requires the owned docked object and base";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0x9252
        || prior.cx != 0x9252 || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0x9252U, 0x76U}, {0x8cf9U, 0x56U},
             {0x9549U, 0x31U}, {0x9249U, 9U}, {0x317fU, 0x40U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto slot = word(0xda24), object = word(0xda2a), pool = word(0x0114);
    if (word(0x0112) != 4 || !pool || !*pool || word(0xda20) != 0x12cc
        || !slot || *slot < 0x1354 || (*slot - 0x1354U) % 4U || (*slot - 0x1354U) / 4U >= 8
        || !object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || word(*slot) != *object || word(*slot + 2U) != 1
        || memory.read_dos_owned_byte(*pool, *object) != 1
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x1aU)) != 2
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x16U)) != 0
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x17U)) != 0
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x18U)) != byte(0x12d5))
        return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x929b; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

// After the owned dialog graphic and screen save, $92a1 installs the
// confirmation records. Drawing and saving the screen remain separate.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
install_millennium_dos_base_probe_recycle_prompt(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Probe recycling prompt requires the owned dialog return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x92a1 || prior.next_target
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0x92a1U, 0x27U}, {0x92c8U, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    if (byte(0x75a8) != 7 || byte(0x75a6) != 0x3f || byte(0x75a7) != 0x31
        || byte(0xda3a) != 0 || byte(0x07d8) != 0) return out;
    out.effects = {"millennium-probe-recycle-prompt-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x7412, W::byte, 7); put(0x7413, W::word, 0x313f); put(0xda3a, W::byte, 1);
    put(0x75a8, W::byte, 2); put(0x75a6, W::word, 0x92c8); put(0xda1e, W::byte, 0);
    put(0x75a9, W::byte, 0); put(0x75aa, W::word, 0);
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x92c5;
    out.accepted = true; out.error.clear(); return out;
}

// $92e0 is the destructive choice. $92e4 is cancellation. Restore the
// caller's hit list before the independent $4bf7 and cursor services.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
confirm_millennium_dos_base_probe_recycle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Probe recycling requires the owned confirmation hit";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e8 || prior.next_target != 0x92e0
        || prior.cx != 0x92e0 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x92c8U, 0x19U}, {0x92e0U, 0x24U}, {0x76cfU, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0xda3a) != 1 || byte(0xda1e) != 0 || byte(0x75a8) != 2
        || byte(0x75a6) != 0xc8 || byte(0x75a7) != 0x92 || byte(0x75a9) != 0xda
        || byte(0x75aa) != 0xe0 || byte(0x75ab) != 0x92 || byte(0x7412) != 7
        || byte(0x7413) != 0x3f || byte(0x7414) != 0x31) return out;
    out.effects = {"millennium-probe-recycle-confirm-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75a8}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 7},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75a6}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x313f},
        {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda1e}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0},
        {4, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda3a}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x92fe; out.checkpoint.next_target = 0x4bf7;
    out.checkpoint.ax = 0; out.accepted = true; out.error.clear(); return out;
}

// $930a follows the owned screen restore and cursor return. $9549 clears
// the allocation bit and type; $9322 refunds the type's compact resource
// record, then clears the base slot. The next screen redraw is still pending.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_base_probe_recycle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceResult& confirmation,
    const MillenniumDosPostGxSequenceCheckpoint& returned) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Probe recycling requires the confirmed restore and owned allocation";
    const auto& confirmed = confirmation.checkpoint;
    if (!confirmation.accepted || confirmed.next_instruction != 0x92fe || confirmed.next_target != 0x4bf7
        || confirmed.ax || !returned.generation || returned.generation != confirmed.generation
        || !returned.game_segment || returned.game_segment != confirmed.game_segment
        || !returned.eon_owned || returned.original_execution_observed || !returned.map_navigation
        || returned.next_instruction != 0x9304 || returned.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto cs = returned.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x930aU, 0x90U}, {0x9549U, 0x31U}, {0x9249U, 9U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto slot = word(cs, 0xda24), object = word(cs, 0xda2a), pool = word(cs, 0x0114);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || word(cs, 0xda20) != 0x12cc
        || byte(cs, 0xda3a) != 0 || byte(cs, 0xda1e) != 0 || byte(cs, 0x07d8) != 0
        || word(cs, 0x75a6) != 0x313f || byte(cs, 0x75a8) != 7
        || !slot || *slot < 0x1354 || (*slot - 0x1354U) % 4U || (*slot - 0x1354U) / 4U >= 8
        || !object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || word(cs, *slot) != *object || word(cs, *slot + 2U) != 1
        || byte(*pool, *object) != 1 || word(*pool, *object + 0x1aU) != 2
        || word(*pool, *object + 0x16U) != 0
        || byte(*pool, *object + 0x18U) != byte(cs, 0x12d5)) return out;
    const unsigned index = (*object - 4U) / 0x50U;
    const auto bitmap = byte(cs, 0x93bbU + index / 8U);
    const auto count = word(cs, 0xda27);
    const auto energy = byte(*pool, *object + 0x0dU);
    const auto base_energy = word(cs, 0x12dc);
    const auto mask0 = byte(cs, 0x2824), mask1 = byte(cs, 0x2825);
    if (!bitmap || !(*bitmap & (0x80U >> (index % 8U))) || !count || !*count || *count > 32
        || !energy || !base_energy || !mask0 || !mask1) return out;
    out.effects = {"millennium-probe-recycle-" + std::to_string(returned.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(cs, 0x93bbU + index / 8U, W::byte, static_cast<std::uint8_t>(*bitmap ^ (0x80U >> (index % 8U))));
    put(cs, 0xda27, W::word, static_cast<std::uint16_t>(*count - 1U));
    put(*pool, *object, W::byte, 0);
    // $9249 maps type one to record zero. The two mask bytes select
    // consecutive packed words beginning at record+$0a.
    unsigned packed = 0x2826;
    for (unsigned i = 0; i < 16; ++i) {
        if (!((i < 8 ? *mask0 : *mask1) & (0x80U >> (i % 8U)))) continue;
        const auto refund = word(cs, packed), stock = word(cs, 0x130aU + 2U * i);
        if (!refund || !stock || packed >= 0x2838U) return {};
        const auto sum = static_cast<std::uint16_t>(*refund + *stock);
        put(cs, 0x130aU + 2U * i, W::word, sum < 50000 ? sum : 50000);
        packed += 2U;
    }
    const auto sum = static_cast<std::uint16_t>(*base_energy + *energy);
    put(cs, 0x12dc, W::word, sum < 50000 ? sum : 50000);
    put(cs, *slot, W::word, 0); put(cs, *slot + 2U, W::word, 0);
    out.checkpoint = returned; out.checkpoint.next_instruction = 0x9391;
    out.checkpoint.next_target = 0x0b76; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
