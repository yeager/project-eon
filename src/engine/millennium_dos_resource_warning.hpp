#pragma once

#include "engine/millennium_dos_secondary_special_wait.hpp"

namespace eon {

// $8233 branches to $830f on either subtraction borrow or population < 50.
// The JMP leaves the map dispatch's $76e9 return on the stack.
[[nodiscard]] inline MillenniumDosSecondarySpecialBranch
prepare_millennium_dos_resource_warning(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosSecondarySpecialBranch out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.map_navigation
        || prior.next_instruction != 0x76e8 || prior.next_target != 0x8233 || prior.cx != 0x8233
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8233U, 0x3cU}, {0x830fU, 0x2dU},
             {0x76cfU, 0x2aU}, {0x30e7U, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto record = word(0xda20), selected = word(0xda2e);
    if (!record || !*record || *record > 0xffd0U || !selected || *selected < 6 || *selected > 45
        || byte(0x75a9) != 0 || word(0x75aa) != 0x8233 || word(0x75a6) != 0x30e7
        || byte(0x75a8) != 3 || byte(0x07d8) != 0 || byte(0xda1f) != 0
        || byte(0x12f7) != 0 || byte(*record + 0x2bU) != 0)
        return out;
    const auto output = word(*record + 0x12U), used = word(*record + 0x14U);
    const auto reserved = word(*record + 0x28U), population = word(*record + 0x10U);
    if (!output || !used || !reserved || !population) return out;
    const bool power = *output < *used || static_cast<unsigned>(*output - *used) < *reserved;
    if (!power && *population >= 50) return out;
    out.accepted = true;
    out.target = 0x830f;
    out.next_instruction = 0x76e9;
    out.ax = power ? 0x0109 : 0x0183;
    out.dx = *selected;
    return out;
}

// The warning uses $8332's fresh input wait, $8335's screen restore and
// $8338's release wait. Only then can its RET reach the saved $76e9.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_resource_warning(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    const MillenniumDosSecondarySpecialInput& input) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.secondary_special_active || prior.next_instruction != 0x8338 || prior.next_target
        || !input.accepted || !input.complete || prior.research_secondary_saved_generation != prior.generation
        || !prior.research_secondary_saved_segment || prior.research_secondary_saved_sha256.size() != 64
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (unsigned i = 0; i < 3; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x8338U + i))
            != game[0x8238U + i]) return std::nullopt;
    auto next = prior;
    next.secondary_special_active = false;
    next.secondary_special_wait_released = false;
    next.map_navigation = next.map_resource_panel = true;
    next.resource_phase = 5; // $76e9 waits with the cursor still hidden.
    next.cx = 0x8180;
    next.status_video_segment = 0xa000;
    next.next_instruction = 0x76e9;
    next.next_target = 0x0b76;
    return next;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult
advance_millennium_dos_resource_warning_wait(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Resource warning cursor return is detached";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || !prior.map_resource_panel || prior.resource_phase != 5
        || prior.cx != 0x8180 || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x07d8) != 0 || byte(0x75a9) != 0 || byte(0x75aa) != 0x33 || byte(0x75ab) != 0x82)
        return out;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return out;
    bool held;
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
        out.checkpoint.resource_phase = 4;
        out.checkpoint.next_instruction = 0x76ec;
        out.checkpoint.next_target = 0x0bdf;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
