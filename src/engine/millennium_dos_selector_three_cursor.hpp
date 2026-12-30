#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"
#include <algorithm>

namespace eon {

// $7b89 calls the same cursor restoration as the other status paths.
// $6bc2 leaves $da09 set. The caller resumes at $7b8c, after the call.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_selector_three_cursor_restore(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Selector-three cursor restoration requires the owned $7b89 caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one || prior.status_sprite_restore_phase
        || prior.next_instruction != 0x7b89 || prior.next_target != 0x6bc2 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto visible = byte(0x07d8);
    if (byte(0xda1d) != 3 || byte(0xda09) != 1 || !visible || *visible > 1) return out;
    // $0edb saves visibility before $0bd7 hides the cursor. The MCGA
    // $0c8b branch restores the saved 8x16 pixels without VGA port I/O.
    if (*visible && byte(0xda05) != 1) return out;
    if (*visible) {
        for (const auto& [start, count] : {std::pair{0x0bd7U, 0x13U}, {0x0c51U, 0x59U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) return out;
        const auto xl = byte(0x07da), xh = byte(0x07db), yl = byte(0x07dc), yh = byte(0x07dd);
        if (!xl || !xh || !yl || !yh) return out;
        const unsigned x = *xl | (static_cast<unsigned>(*xh) << 8U);
        const unsigned y = *yl | (static_cast<unsigned>(*yh) << 8U);
        if (x > 312 || y > 184) return out;
        out.effects = {"millennium-selector-three-hide-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t v) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, v});
        };
        for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
            const auto saved = byte(0x07faU + row * 8U + col);
            if (!saved) { out.effects = {}; return out; }
            put(0xa000, (y + row) * 320U + x + col, *saved);
        }
        put(prior.game_segment, 0x0eda, 1);
        put(prior.game_segment, 0x07d8, 0);
        put(prior.game_segment, 0x07d9, 0);
    } else {
        out.effects = {"millennium-selector-three-hide-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x0eda},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}, {2,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x07d9},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    }
    const auto lo = byte(0xda07), hi = byte(0xda08);
    if (!lo || !hi) return out;
    for (const auto& [start, count] : {std::pair{0x7b89U, 6U}, {0x6bc2U, 0x30U},
             {0x0edbU, 0x0fU}, {0x0eeaU, 0x16U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.checkpoint = prior;
    out.checkpoint.status_sprite_restore_phase = 1;
    out.checkpoint.status_sprite_restore_si = prior.si;
    out.checkpoint.si = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    out.checkpoint.ax = static_cast<std::uint16_t>((prior.ax & 0xff00U) | 1U);
    out.checkpoint.next_instruction = 0x6bca;
    out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_selector_three_cursor_restore(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::optional<MillenniumDosMouseState> mouse = std::nullopt) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Selector-three cursor return requires the owned $6bea continuation";
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    if (!prior.status_update_dispatch || prior.status_update_selector_one || byte(0xda1d) != 3
        || byte(0xda09) != 1) return out;
    const auto saved_visible = byte(0x0eda);
    if (!saved_visible || *saved_visible > 1) return out;
    if (*saved_visible && (byte(0xda05) != 1 || byte(0x07f9) != 0 || !mouse || mouse->buttons > 3))
        return out;
    out = finish_millennium_dos_status_sprite_restore(game, prior, memory);
    if (!out.accepted) return out;
    for (unsigned i = 0; i < 6; ++i)
        if (byte(0x7b89U + i) != game[0x7a89U + i]) {
            out.accepted = false; out.error = "Selector-three cursor caller changed"; return out;
        }
    if (*saved_visible) {
        for (const auto& [start, count] : {std::pair{0x0eeaU, 0x16U}, {0x0bdfU, 0x2eU},
                 {0x09faU, 0x29U}, {0x04efU, 0x2aU}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) {
                    out.accepted = false; out.error = "Selector-three cursor show code differs"; return out;
                }
        const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
            const auto lo = byte(at), hi = byte(at + 1U);
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        const auto xmin = word(0x07e2), xmax = word(0x07e4);
        const auto ymin = word(0x07e6), ymax = word(0x07e8);
        if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax) {
            out.accepted = false; out.error = "Selector-three cursor bounds are unowned"; return out;
        }
        const auto raw_x = std::clamp(mouse->x, *xmin, *xmax);
        const auto y = std::clamp(mouse->y, *ymin, *ymax);
        const unsigned x = raw_x >> 1U;
        if (x > 312 || y > 184 || byte(0x07d8) != 0) {
            out.accepted = false; out.error = "Selector-three cursor position is outside MCGA"; return out;
        }
        const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t v) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, v});
        };
        for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
            const unsigned index = row * 8U + col, at = (y + row) * 320U + x + col;
            const auto background = memory.read_dos_owned_byte(0xa000, static_cast<std::uint16_t>(at));
            const auto ink = byte(0x08eaU + index);
            if (!background || !ink) { out.accepted = false; out.effects = {}; return out; }
            put(prior.game_segment, 0x07faU + index, *background);
            put(0xa000, at, *ink ? *ink : *background);
        }
        const auto put_word = [&](unsigned at, unsigned v) {
            put(prior.game_segment, at, static_cast<std::uint8_t>(v));
            put(prior.game_segment, at + 1U, static_cast<std::uint8_t>(v >> 8U));
        };
        put_word(0x07de, raw_x); put_word(0x07e0, y);
        put_word(0x07da, x); put_word(0x07dc, y); put_word(0x07d6, 0x08ea);
        put(prior.game_segment, 0x07d8, 1);
    }
    out.checkpoint.status_sprite_restore_phase = 4;
    out.checkpoint.next_instruction = 0x7b8c;
    out.checkpoint.next_target = 0x86c7;
    return out;
}

} // namespace eon
