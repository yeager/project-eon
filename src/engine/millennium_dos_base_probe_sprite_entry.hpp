#pragma once

#include "engine/millennium_dos_base_probe_detail.hpp"

namespace eon {

// $5b04 pushes SI and calls $44a6. Unlike the occupied-slot list's
// $5a44 path, this entry does not set $55ae or replace $4109.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult enter_millennium_dos_base_probe_sprite(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base probe sprite requires the owned appearance branch";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8cf9 || prior.next_instruction != 0x5b04
        || prior.next_target || (prior.ax != 0x7c && prior.ax != 0x7d)
        || prior.si != (prior.ax == 0x7c ? 0x5902 : 0x5906) || game.size() != 54391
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
    for (const auto& [start, count] : {std::pair{0x5a7bU, 0x21U}, {0x58f8U, 0x0eU},
             {0x5b04U, 0x0bU}, {0x44a6U, 3U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto slot = word(0xda24), object = word(0xda2a), pool = word(0x0114);
    if (word(0x0112) != 4 || !pool || !*pool || word(0xda20) != 0x12cc
        || !slot || *slot < 0x1354 || (*slot - 0x1354U) % 4U || (*slot - 0x1354U) / 4U >= 8
        || !object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || word(*slot) != *object || word(*slot + 2U) != 1 || byte(0x55ae) != 0 || byte(0xda05) != 4
        || memory.read_dos_owned_byte(*pool, *object) != 1
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x1aU)) != 2
        || memory.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + 0x19U)) != prior.ax - 0x7bU
        || word(prior.si) != 32 || word(prior.si + 2U) != (prior.ax == 0x7c ? 95 : 81)) return out;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x5b05;
    out.checkpoint.next_target = 0x44a6;
    out.checkpoint.helper_segment = cs;
    out.checkpoint.base_occupied_phase = 1;
    out.accepted = true;
    out.error.clear();
    return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_base_probe_sprite(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base probe sprite return is detached";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8cf9 || prior.base_occupied_phase != 1
        || prior.next_instruction != 0x5b05 || prior.next_target != 0x44a6
        || (prior.ax != 0x7c && prior.ax != 0x7d) || prior.si != (prior.ax == 0x7c ? 0x5902 : 0x5906)
        || returned.generation != prior.generation || returned.game_segment != prior.game_segment
        || !returned.eon_owned || returned.original_execution_observed
        || (returned.value_changed ? (returned.next_instruction != 0xd52c || returned.ax != 1 || !video
                || !video->eon_owned || video->original_interrupt_observed || video->generation != prior.generation
                || video->game_segment != prior.game_segment || video->driver_boundary || video->returned_ax != 0x34
                || video->next_address != 0xd52b)
            : (returned.next_instruction != 0x5b94 || returned.ax != 3 || video))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 0x13; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x5b82U + i))
            != game[0x5a82U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.base_occupied_phase = 0;
    out.checkpoint.next_instruction = 0x8d6a;
    out.checkpoint.next_target = 0x9462;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
