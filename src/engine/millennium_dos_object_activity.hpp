#pragma once

#include "engine/millennium_dos_object_scan.hpp"

namespace eon {

struct MillenniumDosObjectActivityStep {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0, target = 0, object_offset = 0, pool_segment = 0;
};

// Service the source-bounded $c462/$c4de prefix. Calls to $b72b
// remain separate, as do the scan's saved CX and subsequent objects.
[[nodiscard]] inline MillenniumDosObjectActivityStep prepare_millennium_dos_object_activity(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const MillenniumDosObjectScan& first,
    const MillenniumDosObjectScanContinuation& call,
    const std::optional<std::uint16_t> after_object = std::nullopt) {
    MillenniumDosObjectActivityStep out;
    out.error = "Object activity requires its owned $c462/$c4de call";
    const auto checked = advance_millennium_dos_object_scan_impl(game, memory, prior, first, true, after_object);
    if (!call.accepted || !checked.accepted || !checked.checkpoint.next_target
        || call.checkpoint.next_instruction != checked.checkpoint.next_instruction
        || call.checkpoint.next_target != checked.checkpoint.next_target
        || call.checkpoint.generation != checked.checkpoint.generation
        || call.checkpoint.game_segment != checked.checkpoint.game_segment
        || call.pool_segment != checked.pool_segment || call.object_offset != checked.object_offset
        || call.remaining != checked.remaining || call.ax != checked.ax
        || (checked.checkpoint.next_target != 0xc462 && checked.checkpoint.next_target != 0xc4de))
        return out;
    const auto cs = prior.game_segment, pool = checked.pool_segment, object = checked.object_offset;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xc462U, 0x10aU}, {0xb72bU, 0x91U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto physical = static_cast<unsigned>(pool) * 16U + object;
    if (static_cast<unsigned>(object) + 0x50U > 0x10000U || physical + 0x50U > 0x100000U) return out;
    for (const auto& [start, count] : {std::pair{0xc462U, 0x10aU}, {0xb72bU, 0x91U},
             {0xc26dU, 0x10cU}, {0x130aU, 30U}, {0xada6U, 6U}, {0xdb06U, 2U}}) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + start;
        if (p + count > 0x100000U || (physical < p + count && p < physical + 0x50U)) return out;
    }
    for (unsigned i = 0; i < 0x50U; ++i) if (!byte(pool, object + i)) return out;
    out.effects = {"millennium-object-activity-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    out.object_offset = object; out.pool_segment = pool;
    if (checked.checkpoint.next_target == 0xc462) {
        const auto kind = byte(pool, object + 0x0eU);
        if (!kind) return out;
        if (*kind == 0x11) {
            std::array<std::uint16_t, 15> totals{};
            for (unsigned i = 0; i < totals.size(); ++i) {
                const auto amount = word(pool, object + 0x22U + 2U * i);
                const auto total = word(cs, 0x130aU + 2U * i);
                if (!amount || !total) return out;
                const auto sum = static_cast<std::uint16_t>(*amount + *total);
                totals[i] = sum >= 0xc351 ? 0xc350 : sum;
            }
            put(pool, object + 0x16U, W::word, 0);
            for (unsigned i = 0; i < totals.size(); ++i) {
                put(pool, object + 0x22U + 2U * i, W::word, 0);
                put(cs, 0x130aU + 2U * i, W::word, totals[i]);
            }
        }
        if (!word(cs, 0xada6)) return out;
        put(cs, 0xada6, W::word, 0x2e);
        out.next_instruction = 0xc4a5; out.target = 0xb72b;
    } else {
        const auto value = word(pool, object + 0x16U);
        if (!value) return out;
        if (!*value) {
            const auto flags = byte(pool, object + 0x4bU);
            if (!flags) return out;
            if (*flags & 0x80U) {
                const unsigned table = 0xc26dU + 4U * (*flags & 0x3fU);
                std::array<std::uint8_t, 16> data{};
                for (unsigned i = 0; i < data.size(); ++i) {
                    const auto v = byte(cs, table + i);
                    if (!v || *v != game[table + i - 0x100U]) return out;
                    data[i] = *v;
                }
                if (!word(cs, 0xdb06)) return out;
                put(cs, 0xdb06, W::word, static_cast<std::uint16_t>(4U * (*flags & 0x3fU)));
                put(pool, object + 0x16U, W::word, 250);
                for (unsigned i = 0; i < 14; ++i) put(pool, object + 0x2aU + i, W::byte, data[i]);
                put(pool, object + 0x3cU, W::word, static_cast<std::uint16_t>(data[14] | (data[15] << 8U)));
                put(pool, object + 0x4bU, W::byte, 0);
            }
            out.next_instruction = 0xb2f8;
        } else {
            if (!word(cs, 0xada6)) return out;
            put(cs, 0xada6, W::word, 0x11);
            out.next_instruction = 0xc4f3; out.target = 0xb72b;
        }
    }
    out.accepted = true; out.error.clear(); return out;
}

// Complete the $b2b4 scan prefix and, where selected, the bounded activity
// prefix. The next movement or $b72b call remains an explicit boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_live_object_scan(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const std::optional<std::uint16_t> after_object = std::nullopt) {
    MillenniumDosPostGxSequenceResult out;
    const auto first = scan_millennium_dos_first_object(game, memory, prior);
    if (!first.accepted) { out.error = first.error; return out; }
    auto scan = advance_millennium_dos_object_scan(game, memory, prior, first, after_object);
    if (scan.accepted && scan.checkpoint.next_instruction == 0xb2e4)
        scan = resolve_millennium_dos_object_activity(game, memory, prior, first, scan, after_object);
    if (!scan.accepted) { out.error = scan.error; return out; }
    out.checkpoint = scan.checkpoint;
    if (out.checkpoint.next_instruction == 0x7be2) {
        out.checkpoint.research_timer_slot = 0;
    } else {
        out.checkpoint.research_timer_phase = 7;
        out.checkpoint.si = scan.object_offset;
        out.checkpoint.ax = scan.ax;
        if (out.checkpoint.next_target == 0xc462 || out.checkpoint.next_target == 0xc4de) {
            const auto activity = prepare_millennium_dos_object_activity(game, memory, prior, first, scan, after_object);
            if (!activity.accepted) { out.error = activity.error; return out; }
            out.effects = activity.effects;
            out.checkpoint.next_instruction = activity.next_instruction;
            out.checkpoint.next_target = activity.target;
        }
    }
    out.accepted = true; out.error.clear(); return out;
}

// $b2fb subtracts the map origin from the object's packed position. The
// nonzero, non-borrow path stores the new position and resumes the scan.
// The special type-one dispatch stays separate. Arrival enters $b371.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_object_movement(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Object movement requires the owned non-arrival $b2fb path";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.research_timer_phase != 7 || prior.next_instruction != 0xb2fb || prior.next_target
        || !prior.status_update_dispatch || !prior.status_update_selector_one || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (unsigned i = 0; i < 0x92U; ++i)
        if (byte(cs, 0xb2fbU + i) != game[0xb1fbU + i]) return out;
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114), origin_x = word(cs, 0xb28e);
    const auto origin_y = word(cs, 0xb28c);
    const auto special = byte(cs, 0xdb18);
    if (!base || !pool || !*pool || !origin_x || !origin_y || !special || prior.si < *base
        || (prior.si - *base) % 0x50U || (prior.si - *base) / 0x50U >= 32U) return out;
    const auto type = byte(*pool, prior.si), mode = byte(*pool, prior.si + 0x0fU);
    const auto x = word(*pool, prior.si + 0x10U), y = word(*pool, prior.si + 0x12U);
    if (!type || !*type || !mode || !x || !y || prior.ax != *x || (!*x && !*y)) return out;
    const unsigned position = static_cast<unsigned>(*pool) * 16U + prior.si + 0x10U;
    if (position + 4U > 0xa0000U) return out;
    for (const auto& [start, count] : {std::pair{0x0112U, 4U}, {0x93bbU, 4U},
             {0xb28cU, 4U}, {0xb2b4U, 0xdcU}, {0xdb18U, 1U}}) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + start;
        if (p + count > 0x100000U || (position < p + count && p < position + 4U)) return out;
    }
    if (!*special && *type == 1 && *y < 0x1eU
        && ((*mode >= 0x0c && *mode < 0x11) || (*mode >= 0x14 && *mode < 0x2e))) {
        // $b328 calls $9549. Its bit index is based on the actual
        // $0004 + n*$50 object offset, not the pool segment address.
        if (*base != 4 || prior.si < 4 || (prior.si - 4U) / 0x50U >= 32U) return out;
        const unsigned index = (prior.si - 4U) / 0x50U;
        const unsigned dirty_at = 0x93bbU + index / 8U;
        const auto dirty = byte(cs, dirty_at);
        const auto count = word(cs, 0xda27);
        if (!dirty || !count || !word(cs, 0xda33)) return out;
        for (const auto& [start, length] : {std::pair{0x9549U, 0x31U}, {0xb328U, 0x15U},
                 {0xbcf4U, 0x38U}, {0x93bbU, 4U}, {0xda27U, 2U}, {0xda33U, 2U}}) {
            const unsigned p = static_cast<unsigned>(cs) * 16U + start;
            const unsigned obj = static_cast<unsigned>(*pool) * 16U + prior.si;
            if (p + length > 0x100000U || (obj < p + length && p < obj + 0x50U)) return out;
            if (start == 0x9549U || start == 0xb328U || start == 0xbcf4U)
                for (unsigned i = 0; i < length; ++i)
                    if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
        }
        out.effects = {"millennium-object-removal-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, dirty_at},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(*dirty ^ (0x80U >> (index & 7U)))},
            {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda27},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint16_t>(*count - 1U)},
            {3, {NativeRuntimeAddressSpace::dos_segmented, *pool, prior.si},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
            {4, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda33},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, prior.si},
            {5, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xdb18},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
        out.checkpoint = prior; out.checkpoint.next_instruction = 0xb339;
        out.checkpoint.next_target = 0xbcf4; out.checkpoint.ax = 6;
        out.accepted = true; out.error.clear(); return out;
    }
    const auto arrival = [&]() {
        out.checkpoint = prior; out.checkpoint.next_instruction = 0xb371;
        out.accepted = true; out.error.clear(); return out;
    };
    unsigned al = *x & 0xffU, ah = *x >> 8U;
    std::uint16_t bx = *y;
    const unsigned dl = *origin_x & 0xffU, dh = *origin_x >> 8U;
    if (al < dl) {
        al += 0x3cU;
        if (!ah) { if (!bx) return arrival(); --bx; }
        ah = (ah - 1U) & 0xffU;
    }
    al = (al - dl) & 0xffU;
    if (ah < dh) {
        ah += 0x18U;
        if (!bx) return arrival();
        --bx;
    }
    ah = (ah - dh) & 0xffU;
    if (bx < *origin_y) return arrival();
    bx = static_cast<std::uint16_t>(bx - *origin_y);
    const auto ax = static_cast<std::uint16_t>(al | (ah << 8U));
    if (!ax && !bx) return arrival();
    out.effects = {"millennium-object-movement-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, *pool, static_cast<unsigned>(prior.si) + 0x10U},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, ax},
        {2, {NativeRuntimeAddressSpace::dos_segmented, *pool, static_cast<unsigned>(prior.si) + 0x12U},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, bx}}};
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb38c; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

// The $b371 dispatch selects $b3b2 for state 3. The ordinary
// counter branch sets state 6; mode $2e sets state 12.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_object_arrival(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Object arrival requires the owned state-three path";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.research_timer_phase != 7 || prior.next_instruction != 0xb371 || prior.next_target
        || !prior.status_update_dispatch || !prior.status_update_selector_one || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xb371U, 0x15U}, {0xb399U, 2U},
             {0xb3b2U, 0x17U}, {0xb3c9U, 0x2cU}, {0xb415U, 6U}, {0xb41bU, 0x24U}, {0xbcf4U, 0x38U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114);
    if (!base || !pool || !*pool || prior.si < *base || (prior.si - *base) % 0x50U
        || (prior.si - *base) / 0x50U >= 32U || word(*pool, prior.si + 0x1aU) != 3
        || !byte(*pool, prior.si).value_or(0) || !byte(*pool, prior.si + 0x0fU)
        || !word(cs, 0xda33)) return out;
    const auto mode = static_cast<std::uint8_t>(*byte(*pool, prior.si + 0x0fU) & 0x3fU);
    const bool special_mode = mode == 0x2e;
    const unsigned counter_at = 0xdb1cU + (mode - 8U);
    if (!special_mode && (mode < 8 || mode == 0x0b || mode == 0x12 || mode == 0x13
        || !byte(cs, counter_at) || *byte(cs, counter_at) >= 8)) return out;
    const unsigned object = static_cast<unsigned>(*pool) * 16U + prior.si;
    if (object + 0x50U > 0xa0000U) return out;
    for (const auto& [start, count] : {std::pair{0x0112U, 4U}, {0xb371U, 0xceU},
             {0xbcf4U, 0x38U}, {0xda33U, 2U}, {0xdb1cU, 0x38U}}) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + start;
        if (p + count > 0x100000U || (object < p + count && p < object + 0x50U)) return out;
    }
    const auto type = byte(*pool, prior.si), active = byte(*pool, prior.si + 0x40U);
    if (!type || !active) return out;
    out.effects = {"millennium-object-arrival-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, *pool, static_cast<unsigned>(prior.si) + 0x1aU},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(special_mode ? 12U : 6U)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, *pool, static_cast<unsigned>(prior.si) + 0x0eU},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, mode},
        {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda33},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, prior.si}}};
    if (!special_mode) out.effects.effects.push_back({4,
        {NativeRuntimeAddressSpace::dos_segmented, cs, counter_at}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(*byte(cs, counter_at) + 1U)});
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb43f; out.checkpoint.next_target = 0xbcf4;
    out.checkpoint.ax = static_cast<std::uint16_t>(7U | ((*type == 2 && *active) ? 0x80U : 0U));
    out.accepted = true; out.error.clear(); return out;
}

// $bcf4 selectors 6 and 7 copy ten object bytes via $bd75 into
// the rotating buffer. $bcc5 then shifts the queue, including any bytes
// just written that lie in its source range. Return through $b43f/$b386.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult return_millennium_dos_object_arrival_sound(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Object arrival sound requires the owned selector-seven buffer and queue";
    const bool removed = prior.next_instruction == 0xb339 && prior.ax == 6;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.research_timer_phase != 7 || (!removed && prior.next_instruction != 0xb43f) || prior.next_target != 0xbcf4
        || (!removed && prior.ax != 7 && prior.ax != 0x87) || !prior.status_update_dispatch
        || !prior.status_update_selector_one || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {removed ? std::pair{0xb339U, 6U} : std::pair{0xb43fU, 7U},
             {0xb386U, 10U}, {0xbcf4U, 0x38U}, {0xbcc5U, 0x2fU}, {0xbd2cU, 0x19U},
             {0xbd75U, 0x35U}, removed ? std::pair{0xbdddU, 7U} : std::pair{0xbde4U, 0x15U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114);
    const auto ring = byte(cs, 0xdad6), cursor = byte(cs, 0xdad7);
    if (!base || !pool || !*pool || !ring || !cursor || *cursor > 7
        || word(cs, removed ? 0xbcb9 : 0xbcbb) != (removed ? 0xbddd : 0xbde4)
        || word(cs, 0xda33) != prior.si || prior.si < *base || (prior.si - *base) % 0x50U
        || (prior.si - *base) / 0x50U >= 32U) return out;
    const auto state = word(*pool, prior.si + 0x1aU);
    const auto mode = byte(*pool, prior.si + 0x0eU);
    if (!state || !mode || (!removed && !((*state == 12 && *mode == 0x2e)
        || (*state == 6 && *mode >= 8 && *mode < 0x40 && *mode != 0x0b
            && *mode != 0x12 && *mode != 0x13 && *mode != 0x2e)))) return out;
    const auto type = byte(*pool, prior.si), active = byte(*pool, prior.si + 0x40U);
    if (!type || !active || (removed ? *type != 0
        : (!*type || prior.ax != (7U | ((*type == 2 && *active) ? 0x80U : 0U))))) return out;
    const unsigned object = static_cast<unsigned>(*pool) * 16U + prior.si;
    const unsigned data = static_cast<unsigned>(cs) * 16U;
    if (object + 0x50U > 0xa0000U || data + 0xdad8U > 0xa0000U
        || (object < data + 0xdad8U && data + 0xda41U < object + 0x50U)) return out;
    std::array<std::uint8_t, 10> sample{};
    for (unsigned i = 0; i < sample.size(); ++i) {
        const auto v = byte(*pool, prior.si + 1U + i);
        if (!v) return out;
        sample[i] = *v;
    }
    const unsigned slot = 0xda76U + 12U * ((*ring + 1U) & 7U);
    std::array<std::uint8_t, 0x2a> queue{};
    for (unsigned i = 0; i < queue.size(); ++i) {
        const auto v = byte(cs, 0xda6fU + i);
        if (!v) return out;
        const unsigned at = 0xda6fU + i;
        queue[i] = at >= slot && at < slot + sample.size() ? sample[at - slot] : *v;
    }
    out.effects = {"millennium-object-arrival-sound-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (prior.ax == 7 || removed) put(0xda41, W::byte, 1);
    put(0xdad6, W::byte, static_cast<std::uint16_t>((*ring + 1U) & 7U));
    if (*cursor < 7) put(0xdad7, W::byte, static_cast<std::uint16_t>(*cursor + 1U));
    for (unsigned i = 0; i < sample.size(); ++i)
        if (slot + i >= 0xda9fU) put(slot + i, W::byte, sample[i]);
    for (unsigned i = 0; i < 0x2aU; ++i) put(0xda75U + i, W::byte, queue[i]);
    put(0xda46, W::word, 1); put(0xda48, W::word, static_cast<std::uint16_t>(slot));
    put(0xda4a, W::word, removed ? 0x156 : static_cast<std::uint16_t>(0xff00U | *byte(*pool, prior.si + 0x0eU)));
    if (!removed) out.effects.effects.push_back({out.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, *pool, static_cast<unsigned>(prior.si) + 0x10U},
        W::word, NativeRuntimeByteOrder::little_endian, 0});
    if (!removed) out.effects.effects.push_back({out.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, *pool, static_cast<unsigned>(prior.si) + 0x12U},
        W::word, NativeRuntimeByteOrder::little_endian, 0});
    out.checkpoint = prior; out.checkpoint.next_instruction = removed ? 0xb2f8 : 0xb38c; out.checkpoint.next_target = 0;
    out.checkpoint.ax = 0;
    out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosDirectionDistance {
    std::uint16_t distance = 0;
    std::array<std::uint16_t, 8> work{}; // $ad94 through $ada2
    std::uint16_t multiply_scratch = 0;
};

// $b691/$b6b3 use the original integer tables and $3ff4/$3e1d.
// Only the returned distance and persistent work words are observable here.
[[nodiscard]] inline std::optional<MillenniumDosDirectionDistance> millennium_dos_direction_distance(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint16_t pool, std::uint16_t object,
    std::uint8_t from, std::uint8_t to, std::uint8_t type) {
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const unsigned obj = static_cast<unsigned>(pool) * 16U + object;
    const auto separate = [&](unsigned at, unsigned size) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + at;
        return p + size <= 0x100000U && !(obj < p + size && p < obj + 0x50U);
    };
    const auto source = [&](unsigned at, unsigned size) {
        if (at < 0x100U || at - 0x100U + size > game.size() || !separate(at, size)) return false;
        for (unsigned i = 0; i < size; ++i)
            if (byte(at + i) != game[at - 0x100U + i]) return false;
        return true;
    };
    if (from > 9 || to > 9 || from == to || obj + 0x50U > 0xa0000U
        || !source(0x3568, 0x100) || !source(0x3d8a, 0xcd) || !source(0x3e09, 0x14)
        || !source(0x3e69, 0x56)
        || !source(0x3ff4, 0x42) || !source(0xb691, 0x9a)
        || !separate(0xad94, 0x12) || !separate(0x3ec9, 2)) return std::nullopt;
    const auto lookup = [&](unsigned dir, std::uint16_t& magnitude, std::uint16_t& angle) {
        const auto m = word(0xb656U + 2U * dir);
        if (!m || !source(0xb656U + 2U * dir, 2)) return false;
        magnitude = *m;
        if (dir == 9) angle = 0xffff;
        else {
            const auto p = word(0x5f9aU + 2U * dir);
            if (!p || !source(0x5f9aU + 2U * dir, 2) || !separate(*p, 2)) return false;
            const auto a = word(*p);
            if (!a) return false;
            angle = *a;
        }
        if (type == 4) {
            magnitude = static_cast<std::uint16_t>((magnitude >> 1U) + (magnitude & 1U));
            angle = static_cast<std::uint16_t>((angle >> 1U) + (angle & 1U));
        }
        return true;
    };
    MillenniumDosDirectionDistance result;
    auto& w = result.work;
    if (!lookup(from, w[0], w[1]) || !lookup(to, w[4], w[5])) return std::nullopt;
    // $b6b3 replaces either $ffff angle with $0080 in both words.
    if (w[1] == 0xffff || w[5] == 0xffff) w[1] = w[5] = 0x80;
    const auto rotate = [&](std::uint16_t angle, std::uint16_t magnitude,
                            std::uint16_t& cx, std::uint16_t& dx) {
        const unsigned q = angle >> 8U, lo = angle & 255U;
        const unsigned i = (q & 1U) ? 255U - lo : lo;
        const unsigned j = (q & 1U) ? lo : 255U - lo;
        const auto a = word(0x3368U + 2U * i), b = word(0x3368U + 2U * j);
        if (!a || !b || !source(0x3368U + 2U * i, 2) || !source(0x3368U + 2U * j, 2))
            return false;
        const auto product = [magnitude](std::uint16_t v) {
            return static_cast<std::uint16_t>((static_cast<std::uint32_t>(v) * magnitude + 0x8000U) >> 16U);
        };
        cx = product(*a); dx = product(*b);
        if (q >= 2) cx = static_cast<std::uint16_t>(0U - cx);
        unsigned parity = q;
        parity ^= parity >> 4U; parity ^= parity >> 2U; parity ^= parity >> 1U;
        if (!(parity & 1U)) dx = static_cast<std::uint16_t>(0U - dx);
        return true;
    };
    if (!rotate(w[1], w[0], w[2], w[3]) || !rotate(w[5], w[4], w[6], w[7]))
        return std::nullopt;
    result.multiply_scratch = w[6]; // $3ff4 leaves its first result at $3ec9.
    const auto absolute_difference = [](std::uint16_t a, std::uint16_t b) {
        const auto d = static_cast<std::uint16_t>(a - b);
        return static_cast<std::uint16_t>((d & 0x8000U) ? 0U - d : d);
    };
    w[3] = absolute_difference(w[3], w[7]);
    w[2] = absolute_difference(w[2], w[6]);
    // $3e69 adds the two square words without carrying the low-word sum
    // into the high word. $3e1d normalizes by pairs of bits and uses $386a.
    const std::uint32_t a = static_cast<std::uint32_t>(w[3]) * w[3];
    const std::uint32_t b = static_cast<std::uint32_t>(w[2]) * w[2];
    std::uint32_t square = (((a >> 16U) + (b >> 16U)) << 16U)
        | static_cast<std::uint16_t>(a + b);
    std::uint16_t scale = 1;
    while (square >> 16U) { square >>= 2U; scale = static_cast<std::uint16_t>(scale << 1U); }
    while (square >= 0x290U) { square >>= 2U; scale = static_cast<std::uint16_t>(scale << 1U); }
    const unsigned root_at = 0x386aU + 2U * square;
    const auto root = word(root_at);
    if (!root || !source(root_at, 2)) return std::nullopt;
    result.distance = static_cast<std::uint16_t>((static_cast<std::uint32_t>(*root) * scale + 0x80U) >> 8U);
    return result;
}

// $b72b returns packed coordinates using either the equal-direction table
// or the original fixed-point unequal-direction calculation.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult return_millennium_dos_object_activity_direction(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Object activity requires the owned $b72b direction path";
    const bool first = prior.next_instruction == 0xc4a5;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.research_timer_phase != 7 || (!first && prior.next_instruction != 0xc4f3)
        || prior.next_target != 0xb72b || !prior.status_update_dispatch || !prior.status_update_selector_one
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xb72bU, 0x91U},
             first ? std::pair{0xc4a5U, 0x39U} : std::pair{0xc4f3U, 0x39U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto base = word(cs, 0x0112), pool = word(cs, 0x0114), target = word(cs, 0xada6);
    if (!base || !pool || !*pool || target != (first ? 0x2e : 0x11) || prior.si < *base
        || (prior.si - *base) % 0x50U || (prior.si - *base) / 0x50U >= 32U) return out;
    const auto type = byte(*pool, prior.si), mode = byte(*pool, prior.si + 0x0eU);
    const auto kind = mode;
    const auto state = word(*pool, prior.si + 0x1aU);
    if (!type || !*type || *type >= 0x40 || !mode || (*mode & 0x3fU) < 8
        || !kind || (*kind & 0x3fU) < 8 || state != (first ? 6 : 12)) return out;
    const unsigned object = static_cast<unsigned>(*pool) * 16U + prior.si;
    if (object + 0x50U > 0xa0000U) return out;
    for (const auto& [start, count] : {std::pair{0x0112U, 4U}, {0xb62eU, 0x18eU},
             {0xc4a5U, 0x86U}, {0xada4U, 8U}, {0xdb1cU, 0x38U}}) {
        const unsigned p = static_cast<unsigned>(cs) * 16U + start;
        if (p + count > 0x100000U || (object < p + count && p < object + 0x50U)) return out;
    }
    const unsigned current_index = (*mode & 0x3fU) - 8U, target_index = *target - 8U;
    if (current_index > 0x26U || target_index > 0x26U) return out;
    const auto table_byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        const auto v = byte(cs, at);
        if (!v || *v != game[at - 0x100U]) return std::nullopt;
        return v;
    };
    const auto current_dir = table_byte(0xb62eU + current_index);
    const auto target_dir = table_byte(0xb62eU + target_index);
    const auto a = table_byte(0xb66aU + current_index), b = table_byte(0xb66aU + target_index);
    const unsigned counter_at = 0xdb1cU + ((*kind & 0x3fU) - 8U);
    const auto counter = byte(cs, counter_at);
    if (!current_dir || !target_dir || !a || !b || !counter
        || !word(cs, 0xada4) || !word(cs, 0xada8) || !word(cs, 0xadaa)) return out;
    std::optional<MillenniumDosDirectionDistance> calculation;
    std::uint16_t distance;
    if (*current_dir == *target_dir) {
        distance = static_cast<std::uint16_t>(*a > *b ? *a - *b : *b - *a);
    } else {
        for (unsigned at = 0xad94; at < 0xada6; ++at) if (!byte(cs, at)) return out;
        if (!word(cs, 0x3ec9)) return out;
        calculation = millennium_dos_direction_distance(game, memory, cs, *pool, prior.si,
            *current_dir, *target_dir, *type);
        if (!calculation) return out;
        distance = calculation->distance;
    }
    const auto x = static_cast<std::uint16_t>((distance % 24U) << 8U);
    const auto y = static_cast<std::uint16_t>(distance / 24U);
    out.effects = {"millennium-object-activity-direction-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (calculation) {
        for (unsigned i = 0; i < 8; ++i) put(cs, 0xad94U + 2U * i, W::word, calculation->work[i]);
        put(cs, 0x3ec9, W::word, calculation->multiply_scratch);
    }
    put(cs, 0xada4, W::word, distance); put(cs, 0xada8, W::word, x); put(cs, 0xadaa, W::word, y);
    put(*pool, prior.si + 0x10U, W::word, x); put(*pool, prior.si + 0x12U, W::word, y);
    put(*pool, prior.si + 0x1aU, W::word, 3); put(*pool, prior.si + 0x0fU, W::byte, *target);
    put(cs, counter_at, W::byte, static_cast<std::uint8_t>(*counter - 1U));
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xb2f8; out.checkpoint.next_target = 0;
    out.checkpoint.ax = x;
    out.accepted = true; out.error.clear(); return out;
}

// $b2f8/$b38c pop the scan count and $b2c3 advances to the next object.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult resume_millennium_dos_object_scan(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Object scan resume requires the owned $b2f8 or $b38c continuation";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.research_timer_phase != 7 || (prior.next_instruction != 0xb2f8
            && prior.next_instruction != 0xb38c) || prior.next_target
        || !prior.status_update_dispatch || !prior.status_update_selector_one || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const unsigned continuation = prior.next_instruction;
    for (unsigned i = 0; i < (continuation == 0xb38c ? 4U : 3U); ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(continuation + i))
            != game[continuation - 0x100U + i]) return out;
    const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0x0112);
    const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0x0113);
    const auto seglo = memory.read_dos_owned_byte(prior.game_segment, 0x0114);
    const auto seghi = memory.read_dos_owned_byte(prior.game_segment, 0x0115);
    if (!lo || !hi || !seglo || !seghi) return out;
    const auto base = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto pool = static_cast<std::uint16_t>(*seglo | (static_cast<unsigned>(*seghi) << 8U));
    if (!pool || prior.si < base || (prior.si - base) % 0x50U || (prior.si - base) / 0x50U >= 32U)
        return out;
    // $b4e0 removes a type-one command before $b386 stores zero
    // coordinates. Its saved scan position remains valid after removal.
    const auto type = memory.read_dos_owned_byte(pool, prior.si);
    if (!type) return out;
    if (!*type) {
        const unsigned index = (prior.si - base) / 0x50U;
        const auto bits = memory.read_dos_owned_byte(prior.game_segment,
            static_cast<std::uint16_t>(0x93bbU + index / 8U));
        // The type-one removal returns through $b339/$bcf4 to $b2f8.
        // The ordinary coordinate-store path returns through $b38c.
        if (base != 4 || (continuation != 0xb38c && continuation != 0xb2f8) || prior.ax || !bits
            || (*bits & (0x80U >> (index & 7U)))) return out;
        const auto count_lo = memory.read_dos_owned_byte(prior.game_segment, 0xda27);
        const auto count_hi = memory.read_dos_owned_byte(prior.game_segment, 0xda28);
        if (!count_lo || !count_hi) return out;
        if (!*count_lo && !*count_hi) {
            for (unsigned i = 0; i < 32; ++i) {
                const auto bit = memory.read_dos_owned_byte(prior.game_segment,
                    static_cast<std::uint16_t>(0x93bbU + i / 8U));
                const auto slot = memory.read_dos_owned_byte(pool, static_cast<std::uint16_t>(base + i * 0x50U));
                if (!bit || (*bit & (0x80U >> (i & 7U))) || !slot || *slot) return out;
            }
            out.checkpoint = prior; out.checkpoint.next_instruction = 0x7be2;
            out.checkpoint.research_timer_phase = 0; out.checkpoint.research_timer_slot = 0;
            out.checkpoint.research_timer_saved_da20 = out.checkpoint.research_timer_project = 0;
            out.checkpoint.status_sprite_restore_phase = 0;
            out.accepted = true; out.error.clear(); return out;
        }
    }
    auto scan = prior;
    scan.research_timer_phase = 6; scan.next_instruction = 0xb2b4; scan.next_target = 0;
    return advance_millennium_dos_live_object_scan(game, memory, scan, prior.si);
}

} // namespace eon
