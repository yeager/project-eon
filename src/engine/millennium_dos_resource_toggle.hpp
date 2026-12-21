#pragma once

#include "engine/millennium_dos_energy_calculation.hpp"

namespace eon {

// $8233 and $833c are the two callbacks in the $30e7 resource panel.
// The successful path runs $863c before waiting at $8260 for release.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_resource_toggle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Resource toggle requires the owned Moon Base callback";
    const bool start = prior.next_target == 0x8233;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.next_instruction != 0x76e8 || (!start && prior.next_target != 0x833c)
        || prior.cx != prior.next_target || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [at, n] : {std::pair{0x8233U, 0x3cU}, {0x833cU, 0x10U},
             {0x30e7U, 0x10U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < n; ++i)
            if (byte(at + i) != game[at - 0x100U + i]) return out;
    if (word(0xda20) != 0x12cc || byte(0xda1f) != 0 || byte(0x07d8) != 0
        || word(0x75aa) != prior.next_target || word(0x75a6) != 0x30e7 || byte(0x75a8) != 3)
        return out;
    const auto flag = byte(0x12f7);
    const auto value = word(0x12dc);
    if (!flag || !value) return out;
    if (start && *flag) {
        out.checkpoint = prior;
        out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76;
        out.checkpoint.status_video_segment = 0xa000;
        out.checkpoint.map_navigation = true;
        out.accepted = true; out.error.clear(); return out;
    }
    if (start) {
        const auto available = word(0x12de), used = word(0x12e0), reserved = word(0x12f4);
        if (!available || !used || !reserved || *available < *used
            || static_cast<unsigned>(*available - *used) < *reserved || *value < 50) {
            out.error = "Resource toggle reaches the separate $830f warning";
            return out;
        }
    }
    out.effects = {"millennium-resource-toggle-" + std::to_string(prior.generation)
        + "-" + std::to_string(initial.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x12f7}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(start)}}};
    auto memory = initial;
    if (!memory.apply(out.effects).accepted) return {};
    const auto energy = plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c);
    if (!energy.accepted) { out.error = energy.error; return out; }
    for (const auto& write : energy.writes) {
        // A recalculation can clear the flag again. Preserve its final value.
        if (write.offset == 0x12f7 && !write.word) {
            out.effects.effects.front().value = write.value;
            continue;
        }
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, write.offset},
            write.word ? MemoryTransferElementWidth::word : MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, write.value});
    }
    out.checkpoint = prior;
    out.checkpoint.map_navigation = out.checkpoint.map_resource_panel = true;
    out.checkpoint.resource_phase = 4;
    out.checkpoint.resource_stage = 0;
    out.checkpoint.next_instruction = 0x8260; out.checkpoint.next_target = 0x0b76;
    out.checkpoint.status_video_segment = 0xa000;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_resource_toggle(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Resource toggle requires the owned $8260 release";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_resource_panel || prior.resource_phase != 4
        || prior.next_instruction != 0x8260 || prior.next_target != 0x0b76
        || (prior.cx != 0x8233 && prior.cx != 0x833c) || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (unsigned i = 0; i < 5; ++i) if (byte(0x8260U + i) != game[0x8160U + i]) return out;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1 || byte(0x07d8) != 0) return out;
    bool held = false;
    if (*keyboard) {
        const auto first = byte(0x2f36), last = byte(0x2f23);
        if (!first || !last) return out;
        held = *first || *last;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return out;
        held = mouse->buttons != 0;
    }
    out.checkpoint = prior;
    if (!held) {
        out.checkpoint.cx = 0x8180;
        out.checkpoint.resource_phase = 3;
        out.checkpoint.resource_status_drawn = out.checkpoint.resource_status_foreground = 0;
        out.checkpoint.resource_status_background.clear();
        out.checkpoint.next_instruction = 0x820d; out.checkpoint.next_target = 0;
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
