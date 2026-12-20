#pragma once

#include "engine/millennium_dos_colony_panel_prefix.hpp"

namespace eon {

// Each return is supplied only after the caller has serviced that call.
// The list is bounded below the callback slot; larger counts remain unknown.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_colony_panel_setup(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::uint16_t returned_target, std::uint16_t returned_to) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Colony setup requires the owned F2 caller and matching service return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x71ca || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    for (unsigned at = 0x71ca; at < 0x7221; ++at)
        if (byte(static_cast<std::uint16_t>(at)) != game[at - 0x100U]) return out;
    if (byte(0x6f98) != 0x21 || byte(0x6f99) != 0x72 || byte(0x6e98) != 1) return out;
    auto next = prior;
    out.effects = {"millennium-colony-setup-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    if (prior.next_instruction == 0x71ef && prior.next_target == 0x4d2c && prior.ax == 0x18
        && returned_target == 0x4d2c && returned_to == 0x71ef) {
        next.ax = 0x19; next.next_instruction = 0x71f5; next.next_target = 0x4d36;
    } else if (prior.next_instruction == 0x71f5 && prior.next_target == 0x4d36 && prior.ax == 0x19
        && returned_target == 0x4d36 && returned_to == 0x71f5) {
        const auto count = byte(0xda26);
        if (!count || *count < 2 || *count > 128) return out;
        put(0x6e95, W::byte, static_cast<std::uint16_t>(*count - 1U));
        for (unsigned i = 0; i < *count - 1U; ++i)
            put(static_cast<std::uint16_t>(0x6e99U + 2U * i), W::word,
                static_cast<std::uint16_t>(0x1384U + 0xc0U * i));
        put(0x6e93, W::byte, 0xff);
        next.next_instruction = 0x7218; next.next_target = 0x72b5;
    } else if (prior.next_instruction == 0x7218 && prior.next_target == 0x72b5
        && returned_target == 0x72b5 && returned_to == 0x7218) {
        put(0xda1e, W::byte, 8);
        next.next_instruction = 0x7220; next.next_target = 0x0b76;
    } else if (prior.next_instruction == 0x7220 && prior.next_target == 0x0b76
        && returned_target == 0x0b76 && returned_to == 0x7220
        && byte(0xda1e) == 8) {
        next.next_instruction = 0x76e9; next.next_target = 0x0b76;
    } else return out;
    out.checkpoint = next; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
