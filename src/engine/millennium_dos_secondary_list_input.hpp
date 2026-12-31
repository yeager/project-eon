#pragma once

#include <algorithm>

#include "engine/millennium_dos_f4_list_navigation.hpp"
#include "engine/millennium_dos_f4_keyboard_poll.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// $9ea6 calls $0b76 after the list draw. In keyboard mode that
// routine waits for both fire keys to clear before showing the cursor.
[[nodiscard]] inline std::optional<bool> millennium_dos_secondary_list_released(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.secondary_list_active || prior.next_instruction != 0x9ea6 || prior.next_target != 0x0b76
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x9ea3U, 4U}, {0x0b76U, 0x19U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return std::nullopt;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return std::nullopt;
    if (*keyboard) {
        const auto first = byte(0x2f36), second = byte(0x2f23);
        if (!first || !second) return std::nullopt;
        return !*first && !*second;
    }
    if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return std::nullopt;
    return !mouse->buttons;
}

// $9fe1 polls $09fa. Only the low button bit enters $9feb;
// all other samples tail-jump to the shared $a0d6 navigation routine.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult dispatch_millennium_dos_secondary_list_input(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Secondary list input requires the owned mode-ten mouse dispatch";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.secondary_list_active || prior.next_instruction != 0x760f || prior.next_target != 0x9fe1
        || prior.ax != 0x9fe1 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9fe1U, 0x0dU}, {0x09faU, 0x29U}, {0x7601U, 0x0fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto xmin = word(0x07e2), xmax = word(0x07e4), ymin = word(0x07e6), ymax = word(0x07e8);
    const auto keyboard=byte(0x07f9);
    if (byte(0xda13) != 6 || byte(0xda1e) != 10 || byte(0x07d9) != 1 || !keyboard || *keyboard > 1
        || word(0x75b3 + 16) != 0x9fe1 || word(0x972a) != 0x2aa6 || word(0x972e) != 38
        || !xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return out;
    NativeRuntimeEffectBatch keys;
    if (*keyboard) {
        const auto poll=poll_millennium_dos_keyboard(game,prior,memory,false);
        if (!poll.accepted) return out;
        keys=poll.effects;
        mouse=MillenniumDosMouseState{poll.x,poll.y,static_cast<std::uint16_t>(poll.left)};
    } else if (!mouse || mouse->buttons > 3) return out;
    out.effects = {"millennium-secondary-list-input-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    if (!*keyboard) {
        put(0x07de, std::clamp(mouse->x, *xmin, *xmax));
        put(0x07e0, std::clamp(mouse->y, *ymin, *ymax));
    } else out.effects=std::move(keys);
    out.checkpoint = prior;
    out.checkpoint.next_instruction = (mouse->buttons & 1U) ? 0x9fee : 0xa0d6;
    out.checkpoint.next_target = (mouse->buttons & 1U) ? 0x9ebc : 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
