#pragma once

#include "engine/millennium_dos_research_secondary_input_dispatch.hpp"
#include "engine/millennium_dos_f4_keyboard_poll.hpp"

#include <algorithm>

namespace eon {

struct MillenniumDosSecondaryLiveDispatch {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    MillenniumDosSecondaryInputDispatch input;
};

// $760f dispatches state 2 to $9f03. $09fa samples INT 33h function 3
// before the button branches. Keyboard and disabled-mouse paths are separate.
[[nodiscard]] inline MillenniumDosSecondaryLiveDispatch
dispatch_millennium_dos_research_secondary_live(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    MillenniumDosSecondaryLiveDispatch out;
    out.error = "Secondary dispatch requires the owned state-two mouse call";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.next_instruction != 0x760f
        || prior.next_target != 0x9f03 || !prior.map_navigation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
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
    for (const auto& [start, count] : {std::pair{0x7601U, 0x0fU}, {0x09faU, 0x29U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto keyboard = byte(0x07f9);
    if (byte(0xda1e) != 2 || word(0x75b3) != 0x9f03
        || byte(0x07d9) != 1 || !keyboard || *keyboard > 1
        || (!*keyboard && (!mouse || mouse->buttons > 3))) return out;
    const auto xmin = word(0x07e2), xmax = word(0x07e4);
    const auto ymin = word(0x07e6), ymax = word(0x07e8);
    if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) return out;
    MillenniumDosF4KeyboardPoll poll;
    if (*keyboard) {
        poll = poll_millennium_dos_keyboard(game, prior, memory, false);
        if (!poll.accepted) { out.error = poll.error; return out; }
    }
    out.input = dispatch_millennium_dos_secondary_buttons(
        game, memory, prior.generation, prior.game_segment, 0x9f03, mouse,
        *keyboard ? std::optional<bool>(poll.left) : std::nullopt);
    if (!out.input.accepted) return out;
    out.effects = {"millennium-secondary-live-sample-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    if (*keyboard) out.effects = std::move(poll.effects);
    else {
        put(0x07de, std::clamp(mouse->x, *xmin, *xmax));
        put(0x07e0, std::clamp(mouse->y, *ymin, *ymax));
    }
    for (auto effect : out.input.effects.effects) {
        effect.order = out.effects.effects.size() + 1U;
        out.effects.effects.push_back(effect);
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = out.input.target
        ? out.input.return_instruction : 0xa0d6;
    out.checkpoint.next_target = out.input.target;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
