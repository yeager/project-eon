#pragma once

#include "engine/millennium_dos_resource_panel_plan.hpp"
#include "engine/millennium_dos_energy_sound_return_eon.hpp"

namespace eon {

// $8222 selects $0109. The source $8228 waits for release, $822b
// clears the action, and $8230 tail-calls cursor show.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_resource_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Resource return requires the owned $8228 input wait";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x8180
        || prior.next_instruction != 0x8228 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x821fU, 0x14U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x75a8) != 3 || byte(0x75a6) != 0xe7 || byte(0x75a7) != 0x30
        || !((byte(0x75aa) == 0x80 && byte(0x75ab) == 0x81)
            || (byte(0x75aa) == 0x33 && byte(0x75ab) == 0x82)
            || (byte(0x75aa) == 0x3c && byte(0x75ab) == 0x83)) || byte(0x07d8) != 0
        || byte(0x0107) != 0 || byte(0x0108) != 0xa0) return r;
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
        r.effects = {"millennium-resource-return-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
        r.checkpoint.next_instruction = 0x8230;
        r.checkpoint.next_target = 0x0bdf;
        r.checkpoint.status_video_segment = 0xa000;
    }
    r.accepted = true; r.error.clear(); return r;
}

// $8230 tail-calls cursor show. Its RET reaches the saved $76e9
// continuation with the cursor already visible.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_resource_map_wait(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult r;
    r.error = "Resource map wait requires the owned visible cursor and input";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || !prior.map_resource_panel
        || prior.resource_phase != 4 || prior.cx != 0x8180 || prior.status_video_segment != 0xa000
        || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return r;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U},
             {0x0bdfU, 8U}, {0x820dU, 0x26U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return r;
    if (byte(0x07d8) != 1 || byte(0x75a9) != 0
        || !((byte(0x75aa) == 0x80 && byte(0x75ab) == 0x81)
            || (byte(0x75aa) == 0x33 && byte(0x75ab) == 0x82)
            || (byte(0x75aa) == 0x3c && byte(0x75ab) == 0x83)))
        return r;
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
