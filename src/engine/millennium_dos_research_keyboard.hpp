#pragma once

#include "engine/millennium_dos_f4_keyboard_poll.hpp"

namespace eon {

// $9ece calls the same $09fa keyboard service as the F4 list. Its
// caller and the selection dispatch differ. The displayed cursor is
// updated separately by the shared $0ebb/$0ecd cursor path.
[[nodiscard]] inline MillenniumDosF4KeyboardPoll poll_millennium_dos_research_keyboard(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosF4KeyboardPoll out;
    out.error = "Research keyboard poll requires the owned $9ece caller and keyboard state";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_research_list
        || prior.next_instruction != 0x760f || prior.next_target != 0x9ece
        || prior.f4_navigation_active || prior.research_list_selection_phase
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9eceU, 8U}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x07d9) != 1 || byte(0x07f9) != 1
        || byte(0xda13) != 1 || byte(0xda1e) != 1) return out;
    const auto repeat = word(0x09f0), x = word(0x07de), y = word(0x07e0);
    const auto first = byte(0x2f23);
    if (!repeat || !x || !y || !first) return out;
    out.x = *x; out.y = *y;
    std::uint16_t next_repeat;
    if (*repeat) {
        const auto last = byte(0x2f36);
        if (!last) return out;
        out.left = *first || *last;
        next_repeat = static_cast<std::uint16_t>(*repeat - 1U);
    } else {
        const auto flags = byte(0x41aa);
        const auto xmin = word(0x07e2), xmax = word(0x07e4);
        const auto ymin = word(0x07e6), ymax = word(0x07e8);
        if (!flags || !xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax)
            return out;
        next_repeat = (*flags & 3U) ? 0 : 4;
        unsigned directions = *first ? 0x10U : 0U;
        for (unsigned i = 0; i < 13; ++i) {
            const auto key = byte(static_cast<std::uint16_t>(0x2f31U + i));
            const auto mask = byte(static_cast<std::uint16_t>(0x07ecU + i));
            if (!key || !mask) return out;
            if (*key) directions |= *mask;
        }
        if (directions & 1U) --out.y;
        if (directions & 2U) ++out.y;
        if ((directions & 4U) && out.x) --out.x;
        if (directions & 8U) ++out.x;
        out.left = (directions & 0x10U) != 0;
        out.x = std::clamp(out.x, *xmin, *xmax);
        out.y = std::clamp(out.y, *ymin, *ymax);
    }
    out.effects = {"millennium-research-keyboard-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x09f0, next_repeat);
    if (!*repeat) { put(0x07de, out.x); put(0x07e0, out.y); }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
