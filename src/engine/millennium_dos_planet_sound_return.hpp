#pragma once

#include "engine/millennium_dos_energy_sound_return_eon.hpp"
#include "engine/millennium_dos_game_session.hpp"

namespace eon {

// $8506 selects $0105. The common $d0c9 service saves the selector
// before either returning or entering the video/SIBM service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult prepare_millennium_dos_planet_sound(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Planet sound requires the owned life graphic return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_planet_panel
        || prior.planet_decimal_field != 2 || prior.next_instruction != 0x8506
        || prior.next_target || prior.ax != 0x44 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x8506U, 0x11U}, {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    const auto enabled = byte(0x0121);
    if (!enabled || byte(0x07d8) != 0 || !byte(0xd0c7) || !byte(0xd0c8)) return r;
    r.effects = {"millennium-planet-sound-save-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xd0c7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x0105}}};
    r.checkpoint = prior;
    r.checkpoint.ax = *enabled ? 0x0105 : 0x13;
    r.checkpoint.next_instruction = *enabled ? 0x850c : 0x0129;
    r.checkpoint.next_target = *enabled ? 0 : 0x91;
    r.accepted = true;
    r.error.clear();
    return r;
}

// $850c waits for input release. $850f clears the selected action,
// and $8514 tail-calls cursor show. A held input leaves the wait in place.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_planet_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Planet return requires the owned input wait";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_planet_panel
        || prior.next_instruction != 0x850c || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x8506U, 0x11U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x07d8) != 0 || byte(0x0107) != 0 || byte(0x0108) != 0xa0) return r;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return r;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return r;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return r;
        held = mouse->buttons != 0;
    }
    r.checkpoint = prior;
    if (!held) {
        r.effects = {"millennium-planet-return-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        r.checkpoint.next_instruction = 0x8514;
        r.checkpoint.next_target = 0x0bdf;
        r.checkpoint.status_video_segment = 0xa000;
    }
    r.accepted = true;
    r.error.clear();
    return r;
}

// The cursor is visible after the planet panel's tail-call to $0bdf.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_planet_map_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Planet map wait requires the owned visible cursor and input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_planet_panel
        || prior.planet_decimal_field != 2 || prior.status_video_segment != 0xa000
        || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}, {0x8506U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x07d8) != 1 || byte(0x75a9) != 0 || byte(0x75aa) != 0x3c
        || byte(0x75ab) != 0x84) return r;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return r;
    bool held;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return r;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return r;
        held = mouse->buttons != 0;
    }
    r.checkpoint = prior;
    if (!held) { r.checkpoint.next_instruction = 0x76ec; r.checkpoint.next_target = 0x0bdf; }
    r.accepted = true; r.error.clear(); return r;
}

} // namespace eon
