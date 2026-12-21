#pragma once

#include "engine/millennium_dos_base_probe_selection.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

namespace eon {

// $8d4f draws index $10 before resolving the selected object's
// appearance. The ordinary graphics service owns the actual drawing.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_base_probe_detail(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base probe detail requires the owned docked selection";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8cf9 || prior.next_instruction != 0x8d4f
        || prior.next_target || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0x8d4fU, 0x2dU}, {0x5a7bU, 0x21U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto slot = word(cs, 0xda24), object = word(cs, 0xda2a), pool = word(cs, 0x0114);
    if (word(cs, 0x0112) != 4 || !pool || !*pool || word(cs, 0xda20) != 0x12cc
        || !slot || *slot < 0x1354 || (*slot - 0x1354U) % 4U || (*slot - 0x1354U) / 4U >= 8
        || !object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || word(cs, *slot) != *object || word(cs, *slot + 2U) != 1
        || byte(*pool, *object) != 1 || word(*pool, *object + 0x1aU) != 2
        || byte(*pool, *object + 0x4fU) != 0 || byte(cs, 0x07d8) != 0) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x8d55;
    out.checkpoint.next_target = 0x5b1f; out.checkpoint.ax = 0x10; out.checkpoint.remaining = 0;
    out.accepted = true; out.error.clear(); return out;
}

// After the actual $5b1f return, $8d59 loads the object and $8d67
// calls $5a7b with its appearance byte. No graphics receipt is inferred.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_base_probe_icon(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxEgaReturnCheckpoint& returned,
    const MillenniumDosPostGxFinalVideoReturnCheckpoint* video = nullptr) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base probe icon return is detached";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8cf9 || prior.next_instruction != 0x8d55
        || prior.next_target != 0x5b1f || prior.ax != 0x10 || returned.generation != prior.generation
        || returned.game_segment != prior.game_segment || !returned.eon_owned || returned.original_execution_observed
        || (!returned.value_changed && (returned.next_instruction != 0x5b94 || returned.ax != 3 || video))
        || (returned.value_changed && (returned.next_instruction != 0xd52c || returned.ax != 1 || !video
            || !video->eon_owned || video->original_interrupt_observed || video->generation != prior.generation
            || video->game_segment != prior.game_segment || video->driver_boundary
            || video->returned_ax != 0x34 || video->next_address != 0xd52b))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(cs, at), hi = byte(cs, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x2d; ++i)
        if (byte(cs, 0x8d4fU + i) != game[0x8c4fU + i]) return out;
    const auto object = word(0xda2a), pool = word(0x0114), slot = word(0xda24);
    if (word(0x0112) != 4 || word(0xda20) != 0x12cc || !pool || !*pool || !object
        || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || !slot || *slot < 0x1354 || (*slot - 0x1354U) % 4U || (*slot - 0x1354U) / 4U >= 8
        || word(*slot) != *object || word(*slot + 2U) != 1
        || byte(*pool, *object) != 1 || byte(*pool, *object + 0x1aU) != 2) return out;
    const auto appearance = byte(*pool, *object + 0x19U);
    if (!appearance || *appearance > 2) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x8d67;
    out.checkpoint.next_target = 0x5a7b; out.checkpoint.ax = *appearance;
    out.accepted = true; out.error.clear(); return out;
}

// $5a7b returns immediately for zero. The first two source template
// selectors resolve to $5b04, whose positioning service remains separate.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_base_probe_appearance(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base probe appearance is outside the verified selectors";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x8cf9 || prior.next_instruction != 0x8d67
        || prior.next_target != 0x5a7b || prior.ax > 2 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0x5a7bU, 0x21U}, {0x5b04U, 0x0bU}, {0x58f8U, 4U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    if (!prior.ax) {
        out.checkpoint.next_instruction = 0x8d6a; out.checkpoint.next_target = 0x9462;
    } else {
        const unsigned index = prior.ax - 1U;
        const auto lo = byte(0x58f8U + 2U * index), hi = byte(0x58f9U + 2U * index);
        if (!lo || !hi || *hi || *lo != index) return out;
        out.checkpoint.ax = static_cast<std::uint16_t>(0x7cU + *lo);
        out.checkpoint.si = static_cast<std::uint16_t>(0x5902U + 4U * index);
        out.checkpoint.next_instruction = 0x5b04; out.checkpoint.next_target = 0;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
