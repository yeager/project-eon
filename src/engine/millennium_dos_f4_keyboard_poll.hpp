#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

#include <algorithm>

namespace eon {

struct MillenniumDosF4KeyboardPoll {
    bool accepted = false, left = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t x = 0, y = 0;
};

// $ba77 calls $09fa. In keyboard mode $0a24 either samples the
// two fire keys while the repeat counter runs, or calls $0a4b to
// update the raw position. Displayed coordinates $07da/$07dc are
// updated separately by the cursor routines, never by $09fa.
[[nodiscard]] inline MillenniumDosF4KeyboardPoll poll_millennium_dos_keyboard(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, bool cursor_poll, bool cursor_draw = false) {
    MillenniumDosF4KeyboardPoll out;
    out.error = "F4 keyboard poll requires the owned $ba77 caller and keyboard state";
    const bool colony_wait = !cursor_draw && !cursor_poll && prior.cx == 0x71ca
        && prior.map_navigation && prior.next_instruction == 0x71d9 && prior.next_target == 0x09fa;
    const bool colony_list = !cursor_draw && !cursor_poll && prior.cx == 0x71ca
        && prior.map_navigation && prior.next_instruction == 0x760f && prior.next_target == 0x7256;
    const bool colony_selection = !cursor_draw && !cursor_poll && prior.cx == 0x71ca
        && prior.map_navigation && prior.next_instruction == 0x7241 && prior.next_target == 0x09fa;
    const bool secondary_list = !cursor_draw && !cursor_poll && prior.secondary_list_active
        && prior.next_instruction == 0x760f && prior.next_target == 0x9fe1;
    const bool completed_list = !cursor_draw && !cursor_poll && prior.map_navigation
        && prior.next_instruction == 0x760f && prior.next_target == 0x9f03;
    const bool caller = colony_wait || colony_list || colony_selection || secondary_list || completed_list || (cursor_draw
        ? (prior.next_instruction == 0x0ecd && prior.next_target == 0x0124)
            || (prior.next_instruction == 0x76ec && prior.next_target == 0x0bdf && prior.map_navigation)
        : cursor_poll
        ? prior.next_instruction == 0xd3d2 && prior.next_target == 0x0ebb
        : prior.next_instruction == 0x760f && prior.next_target == 0xba77
            && !prior.f4_navigation_active && !prior.f4_cancel_phase);
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !caller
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
    const bool map_draw = cursor_draw && prior.next_instruction == 0x76ec;
    for (const auto& [start, count] : {std::pair{completed_list ? 0x9f03U : secondary_list ? 0x9fe1U : colony_selection ? 0x723bU : colony_list ? 0x7256U : colony_wait ? 0x71d6U : map_draw ? 0x76ecU : cursor_draw ? 0x0ecdU : cursor_poll ? 0x0ebbU : 0xba77U,
                completed_list ? 0x1eU : secondary_list ? 0x0dU : colony_selection ? 0x1bU : colony_list ? 0x60U : colony_wait ? 3U : map_draw ? 7U : cursor_draw ? 0x0dU : cursor_poll ? 0x1fU : 0x0eU},
             {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x07d9) != 1 || byte(0x07f9) != 1) return out;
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
        // SUB DX,1 wraps. The leftward SUB CX,1 is undone on borrow.
        if (directions & 1U) --out.y;
        if (directions & 2U) ++out.y;
        if ((directions & 4U) && out.x) --out.x;
        if (directions & 8U) ++out.x;
        out.left = (directions & 0x10U) != 0;
        out.x = std::clamp(out.x, *xmin, *xmax);
        out.y = std::clamp(out.y, *ymin, *ymax);
    }
    out.effects = {"millennium-f4-keyboard-" + std::to_string(prior.generation)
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

[[nodiscard]] inline MillenniumDosF4KeyboardPoll poll_millennium_dos_f4_keyboard(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    return poll_millennium_dos_keyboard(game, prior, memory, false);
}

// $0ebb calls $09fa again, halves CX and compares the *displayed*
// position. A difference calls $0ecd, which runs video setup and
// $0be7 twice. The existing cursor renderer handles that latter call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_keyboard_cursor_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Keyboard cursor poll requires owned displayed coordinates and cursor code";
    const auto byte = [&](std::uint16_t at) {
        return memory.read_dos_owned_byte(prior.game_segment, at);
    };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto poll = poll_millennium_dos_keyboard(game, prior, memory, true);
    if (!poll.accepted) return out;
    for (const auto& [start, count] : {std::pair{0x0c0aU, 0x0dU}, {0x0be7U, 0x23U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto x = word(0x07da), y = word(0x07dc);
    if (!x || !y || byte(0x07d8) != 1) return out;
    out.effects = poll.effects;
    out.checkpoint = prior;
    if ((poll.x >> 1U) != *x || poll.y != *y) {
        out.checkpoint.next_instruction = 0x0ecd;
        out.checkpoint.next_target = 0x0124;
    } else {
        out.checkpoint.next_instruction = 0xd3d5;
        out.checkpoint.next_target = 0x7601;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

// The second $0be7 toggles the cursor on and $0c0a calls $09fa
// again. Apply these effects before the existing $0ecd renderer so
// it uses the newly sampled raw coordinates and repeat counter.
[[nodiscard]] inline MillenniumDosF4KeyboardPoll prepare_millennium_dos_keyboard_cursor_draw_poll(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    auto out = poll_millennium_dos_keyboard(game, prior, memory, false, true);
    if (!out.accepted) return out;
    const unsigned start = prior.next_instruction == 0x76ec ? 0x0bdfU : 0x0c0aU;
    const unsigned count = start == 0x0bdf ? 0x2eU : 0x0dU;
    for (unsigned i = 0; i < count; ++i) {
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
            != game[start - 0x100U + i]) {
            out.accepted = false;
            out.error = "Keyboard cursor draw requires the owned $0c0a source";
            out.effects = {};
            return out;
        }
    }
    return out;
}

} // namespace eon
