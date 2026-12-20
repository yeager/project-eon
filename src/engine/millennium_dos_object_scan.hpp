#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"
#include <bit>

namespace eon {

struct MillenniumDosObjectScan {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t pool_segment = 0, object_offset = 0, remaining = 0;
    std::uint8_t index = 0, type = 0;
    std::uint64_t memory_revision = 0;
};

// $b2b4 loads DS:SI from $0112. The loop skips empty 80-byte
// objects without decrementing CX; the first nonzero type reaches $b2c9.
[[nodiscard]] inline MillenniumDosObjectScan scan_millennium_dos_first_object(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosObjectScan out;
    out.error = "Object scan requires the owned $b2b4 status return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || !prior.status_update_selector_one || prior.research_timer_phase != 6
        || prior.next_instruction != 0xb2b4 || prior.next_target || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(prior.game_segment, at), hi = byte(prior.game_segment, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x15U; ++i)
        if (byte(prior.game_segment, 0xb2b4U + i) != game[0xb1b4U + i]) return out;
    const auto base = word(0x0112), segment = word(0x0114), count = word(0xda27);
    if (!base || !segment || !*segment || !count || !*count || *count > 32
        || static_cast<unsigned>(*base) + 32U * 0x50U - 1U > 0xffffU
        || static_cast<unsigned>(*segment) * 16U + *base + 32U * 0x50U > 0x100000U) return out;
    std::array<std::uint8_t, 4> bitmap{};
    unsigned used = 0;
    for (unsigned i = 0; i < bitmap.size(); ++i) {
        const auto value = byte(prior.game_segment, 0x93bbU + i);
        if (!value) return out;
        bitmap[i] = *value;
        used += static_cast<unsigned>(std::popcount(static_cast<unsigned>(*value)));
    }
    if (used != *count) return out;
    for (unsigned i = 0; i < 32; ++i) {
        const auto offset = static_cast<std::uint16_t>(*base + i * 0x50U);
        const auto type = byte(*segment, offset);
        const bool occupied = (bitmap[i / 8U] & (0x80U >> (i % 8U))) != 0;
        if (!type || (*type != 0) != occupied) return out;
        if (*type) {
            out.checkpoint = prior;
            out.checkpoint.next_instruction = 0xb2c9;
            out.pool_segment = *segment; out.object_offset = offset; out.remaining = *count;
            out.index = static_cast<std::uint8_t>(i); out.type = *type;
            out.memory_revision = memory.revision();
            out.accepted = true; out.error.clear(); return out;
        }
    }
    return out;
}

struct MillenniumDosObjectScanContinuation {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::uint16_t pool_segment = 0, object_offset = 0, remaining = 0, ax = 0, bx = 0;
};

// $b2c9 skips stationary objects unless type 2 has a nonzero activity
// byte. Stop before a movement or activity handler. Exhaustion returns
// through $b390/$7b7e to the status caller at $7be2.
[[nodiscard]] inline MillenniumDosObjectScanContinuation advance_millennium_dos_object_scan_impl(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const MillenniumDosObjectScan& first,
    const bool resolve_activity, const std::optional<std::uint16_t> after_object = std::nullopt) {
    MillenniumDosObjectScanContinuation out;
    out.error = "Object scan continuation requires the owned first-object receipt";
    const auto checked = scan_millennium_dos_first_object(game, memory, prior);
    if (!first.accepted || !checked.accepted || first.memory_revision != memory.revision()
        || first.checkpoint.generation != checked.checkpoint.generation
        || first.checkpoint.game_segment != checked.checkpoint.game_segment
        || first.checkpoint.next_instruction != 0xb2c9 || first.checkpoint.next_target
        || first.pool_segment != checked.pool_segment || first.object_offset != checked.object_offset
        || first.remaining != checked.remaining || first.index != checked.index || first.type != checked.type) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb2c9U, 0x32U}, {0xb390U, 3U},
             {0x7b75U, 10U}, {0x7bdcU, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    const auto base = word(prior.game_segment, 0x0112);
    if (!base) return out;
    if (after_object && (*after_object < *base || (*after_object - *base) % 0x50U
        || (*after_object - *base) / 0x50U >= 32U)) return out;
    unsigned remaining = first.remaining;
    for (unsigned i = first.index; i < 32; ++i) {
        const auto at = static_cast<std::uint16_t>(*base + i * 0x50U);
        const auto bits = byte(prior.game_segment, 0x93bbU + i / 8U);
        const auto type = byte(first.pool_segment, at);
        if (!bits || !type || ((*bits & (0x80U >> (i % 8U))) != 0) != (*type != 0)) return out;
        if (!*type) continue;
        // $b2f8 restores CX and $b2c3 decrements it before advancing SI.
        // Count occupied records already visited by the caller.
        if (after_object && at <= *after_object) {
            if (!remaining) return out;
            --remaining;
            if (!remaining) {
                out.checkpoint = prior; out.checkpoint.next_instruction = 0x7be2;
                out.checkpoint.research_timer_phase = 0;
                out.checkpoint.research_timer_saved_da20 = out.checkpoint.research_timer_project = 0;
                out.checkpoint.research_timer_slot = 0; out.checkpoint.status_sprite_restore_phase = 0;
                out.accepted = true; out.error.clear(); return out;
            }
            continue;
        }
        const auto x = word(first.pool_segment, at + 0x10U);
        const auto y = word(first.pool_segment, at + 0x12U);
        if (!x || !y || !remaining) return out;
        out.checkpoint = prior; out.pool_segment = first.pool_segment;
        out.object_offset = at; out.remaining = static_cast<std::uint16_t>(remaining);
        out.ax = *x; out.bx = *y;
        if (*x || *y) {
            out.checkpoint.next_instruction = 0xb2fb;
            out.accepted = true; out.error.clear(); return out;
        }
        if (*type == 2) {
            const auto activity = byte(first.pool_segment, at + 0x40U);
            if (!activity) return out;
            if (*activity) {
                if (!resolve_activity) {
                    out.checkpoint.next_instruction = 0xb2e4;
                    out.accepted = true; out.error.clear(); return out;
                }
                const auto state = byte(first.pool_segment, at + 0x1aU);
                if (!state) return out;
                if (*state == 6 || *state == 12) {
                    out.checkpoint.next_instruction = *state == 6 ? 0xb2f8 : 0xb2f3;
                    out.checkpoint.next_target = *state == 6 ? 0xc462 : 0xc4de;
                    out.ax = *state;
                    out.accepted = true; out.error.clear(); return out;
                }
                // $b2f8 restores CX and advances to $b2c3 without a call.
            }
        }
        if (!--remaining) {
            out.checkpoint = prior;
            out.checkpoint.next_instruction = 0x7be2;
            out.checkpoint.research_timer_phase = 0;
            out.checkpoint.research_timer_saved_da20 = out.checkpoint.research_timer_project = 0;
            out.checkpoint.status_sprite_restore_phase = 0;
            out.remaining = 0; out.accepted = true; out.error.clear(); return out;
        }
    }
    return out;
}

[[nodiscard]] inline MillenniumDosObjectScanContinuation advance_millennium_dos_object_scan(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const MillenniumDosObjectScan& first,
    const std::optional<std::uint16_t> after_object = std::nullopt) {
    return advance_millennium_dos_object_scan_impl(game, memory, prior, first, false, after_object);
}

// Resolve the state dispatch at $b2e4. The two actual calls remain
// service boundaries. Other states fall through to the next object.
[[nodiscard]] inline MillenniumDosObjectScanContinuation resolve_millennium_dos_object_activity(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const MillenniumDosObjectScan& first,
    const MillenniumDosObjectScanContinuation& activity,
    const std::optional<std::uint16_t> after_object = std::nullopt) {
    MillenniumDosObjectScanContinuation out;
    out.error = "Object activity requires its owned $b2e4 scan result";
    const auto checked = advance_millennium_dos_object_scan(game, memory, prior, first, after_object);
    if (!activity.accepted || !checked.accepted || checked.checkpoint.next_instruction != 0xb2e4
        || activity.checkpoint.next_instruction != 0xb2e4 || activity.checkpoint.next_target
        || activity.checkpoint.generation != checked.checkpoint.generation
        || activity.checkpoint.game_segment != checked.checkpoint.game_segment
        || activity.pool_segment != checked.pool_segment || activity.object_offset != checked.object_offset
        || activity.remaining != checked.remaining) return out;
    return advance_millennium_dos_object_scan_impl(game, memory, prior, first, true, after_object);
}

} // namespace eon
