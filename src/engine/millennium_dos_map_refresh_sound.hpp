#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $bcf4 selector four resolves the selected colony's item through
// $bdc1/$bce0, rotates the sound queue, then returns to $a2e7.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_map_refresh_sound(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map refresh sound requires owned selector-four queue and colony";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0xa2e7
        || prior.next_target != 0xbcf4 || prior.ax != 4 || prior.remaining || prior.stream_call_depth
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xa2e2U, 5U}, {0xbcadU, 10U},
             {0xbcc5U, 0x2fU}, {0xbcf4U, 0x38U}, {0xbd2cU, 0x19U},
             {0xbdc1U, 0x17U}, {0xbce0U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto index = word(cs, 0xda31), bank = word(cs, 0x0116);
    const auto ring = byte(cs, 0xdad7);
    if (!index || *index >= 32 || !bank || !*bank || !ring || *ring > 7 || !byte(cs, 0xda41))
        return out;
    const auto colony = word(cs, 0x27c4U + *index * 2U);
    if (!colony) return out;
    const auto item = word(cs, *colony + 2U);
    if (!item || *item > 0x7fff) return out;
    const auto pointer = word(*bank, *item * 2U);
    if (!pointer) return out;
    std::array<std::uint8_t, 0x2a> queue{};
    for (unsigned i = 0; i < queue.size(); ++i) {
        const auto v = byte(cs, 0xda6fU + i);
        if (!v) return out;
        queue[i] = *v;
    }
    out.effects = {"millennium-map-refresh-sound-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda41, W::byte, 1);
    if (*ring < 7) put(0xdad7, W::byte, static_cast<std::uint16_t>(*ring + 1U));
    for (unsigned i = 0; i < queue.size(); ++i) put(0xda75U + i, W::byte, queue[i]);
    put(0xda46, W::word, 2); put(0xda48, W::word, *pointer); put(0xda4a, W::word, 0x154);
    out.checkpoint = prior; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

// $a2e7 selects the same colony, marks it, advances the low byte of
// $db16 when below ten, and calls $ad21. Its table service is pending.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_map_refresh_record(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map refresh record requires the returned selector-four sound";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0xa2e7 || prior.next_target
        || prior.ax != 4 || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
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
    for (const auto& [start, count] : {std::pair{0xa2e7U, 0x35U}, {0xad21U, 0x18U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto index = word(0xda31), duration = word(0xdb16);
    if (!index || *index >= 32 || !duration) return out;
    const auto record = word(0x27c4U + 2U * *index);
    if (!record || *record == 0xffffU || !byte(*record + 0x1aU)) return out;
    const auto low = static_cast<std::uint8_t>(*duration + 1U);
    const auto updated = low < 10 ? static_cast<std::uint16_t>((*duration & 0xff00U) | low) : *duration;
    const auto remaining = static_cast<std::uint16_t>(*duration & 0xff00U | low);
    out.effects = {"millennium-map-refresh-record-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(*record + 0x1aU, W::byte, 1);
    if (low < 10) put(0xdb16, W::word, updated);
    put(0xa19e, W::word, remaining); put(0xa1a0, W::byte, 0);
    put(0xa1a1, W::byte, 0); put(0xa6c0, W::word, 0);
    out.checkpoint = prior; out.checkpoint.ax = remaining;
    out.checkpoint.next_instruction = 0xad2a; out.checkpoint.next_target = 0xabe6;
    out.accepted = true; out.error.clear(); return out;
}

// $ad21 has returned from $abe6. The $ad87 tail returns immediately
// for a busy state below three; other states require a video service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_map_refresh_reset(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Map refresh reset requires returned table and busy state below three";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.map_function_nine == prior.map_function_ten
        || prior.status_update_dispatch || prior.next_instruction != 0xad2a || prior.next_target
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xad21U, 0x18U}, {0xad87U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto busy = byte(0xda30);
    if (!busy || *busy >= 3) return out;
    out.effects = {"millennium-map-refresh-reset-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at}, W::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xabd8, 0x34); put(0xabda, 0x60);
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xa319;
    out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
