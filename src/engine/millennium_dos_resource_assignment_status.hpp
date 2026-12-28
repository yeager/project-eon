#pragma once

#include "engine/millennium_dos_resource_assignment.hpp"

namespace eon {

struct MillenniumDosResourceAssignmentStatus {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    bool assigned = false;
};

// $7b95 is reached after the selector-three drawing and status services.
// $c3f7 selects an object using the first BIOS tick sample. Only an eligible
// object consumes the second sample. The $bd75 handler copies its ten-byte
// sound descriptor before $bd2c shifts the queue. These writes overlap, so
// they must be applied in source order.
[[nodiscard]] inline MillenniumDosResourceAssignmentStatus
advance_millennium_dos_status_resource_assignment(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& initial,
    std::uint16_t first_dx, std::optional<std::uint16_t> second_dx) {
    MillenniumDosResourceAssignmentStatus out;
    out.error = "Resource status requires the owned selector-three caller and clock samples";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one
        || prior.next_instruction != 0x7b95 || prior.next_target != 0xc3f7
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7b86U, 0x3cU}, {0x7bc9U, 2U},
             {0xbcadU, 6U}, {0xbcf4U, 0x38U}, {0xbcc5U, 0x2fU}, {0xbd2cU, 0x19U},
             {0xbd75U, 0x35U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (byte(cs, 0xda1d) != 3 || word(cs, 0x7bc9) != 0x7b86
        || word(cs, 0xbcb1) != 0xbd75 || word(cs, 0xbd27) != 0xbd2c) return out;
    const auto assignment = assign_millennium_dos_resource(game, initial, cs, first_dx, second_dx);
    if (!assignment.accepted) { out.error = assignment.error; return out; }
    auto memory = initial;
    if (assignment.target) {
        const auto base = word(cs, 0x0112), pool = word(cs, 0x0114);
        const auto cursor = byte(cs, 0xdad7), ring = byte(cs, 0xdad6), enabled = byte(cs, 0xda41);
        if (!base || !pool || !*pool || !cursor || *cursor > 7 || !ring || !enabled
            || assignment.target != 0xbcf4 || assignment.next_instruction != 0xc461
            || (assignment.ax != 2 && assignment.ax != 0x82)) return out;
        const unsigned object = assignment.object;
        if (object < *base || (object - *base) % 0x50U || (object - *base) / 0x50U >= 32) return out;
        // The DOS pool must not alias the code, queue or ring storage.
        const unsigned pool_start = static_cast<unsigned>(*pool) * 16U + *base;
        const unsigned code_start = static_cast<unsigned>(cs) * 16U + 0x100U;
        const unsigned code_end = static_cast<unsigned>(cs) * 16U + 0xdb00U;
        if (pool_start + 32U * 0x50U > 0x100000U
            || (pool_start < code_end && code_start < pool_start + 32U * 0x50U)) return out;
        const auto applied = memory.apply(assignment.effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
        const unsigned index = (static_cast<unsigned>(*ring) + 1U) & 7U;
        const unsigned destination = 0xda76U + index * 12U;
        NativeRuntimeEffectBatch descriptor{"millennium-resource-descriptor-" + std::to_string(memory.revision()),
            true, {}};
        const auto put = [&](NativeRuntimeEffectBatch& batch, unsigned at, MemoryTransferElementWidth width,
                             std::uint16_t value) {
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        if (!(assignment.ax & 0x80U)) put(descriptor, 0xda41, W::byte, 1);
        if (*cursor < 7) put(descriptor, 0xdad7, W::byte, static_cast<std::uint16_t>(*cursor + 1U));
        put(descriptor, 0xdad6, W::byte, static_cast<std::uint16_t>(index));
        for (unsigned i = 0; i < 10; ++i) {
            const auto v = byte(*pool, object + 1U + i);
            if (!v) return out;
            put(descriptor, destination + i, W::byte, *v);
        }
        if (!memory.apply(descriptor).accepted) return out;
        NativeRuntimeEffectBatch queue{"millennium-resource-queue-" + std::to_string(memory.revision()), true, {}};
        std::array<std::uint8_t, 0x2a> old{};
        for (unsigned i = 0; i < old.size(); ++i) {
            const auto v = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xda6fU + i));
            if (!v) return out;
            old[i] = *v;
        }
        for (unsigned i = 0; i < old.size(); ++i) put(queue, 0xda75U + i, W::byte, old[i]);
        put(queue, 0xda46, W::word, 1);
        put(queue, 0xda48, W::word, static_cast<std::uint16_t>(destination));
        put(queue, 0xda4a, W::word, 0x152);
        if (!memory.apply(queue).accepted) return out;
        out.assigned = true;
    }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x7b98;
    out.checkpoint.next_target = 0xbf3f;
    out.memory = std::move(memory);
    out.accepted = true; out.error.clear(); return out;
}

// $bf3f returns immediately when inactive or all ten bits are set.
// An empty mask scans ten zero bits and returns without dispatching.
// Other active masks require their selected service continuation.
[[nodiscard]] inline MillenniumDosResourceAssignmentStatus
finish_millennium_dos_status_resource_assignment(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& initial) {
    MillenniumDosResourceAssignmentStatus out;
    out.error = "Resource status requires the owned inactive sound service";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one
        || prior.next_instruction != 0x7b98 || prior.next_target != 0xbf3f
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return initial.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x7b98U, 0x2aU}, {0xbf3fU, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto activity = byte(0xda42), lo = byte(0xda43), hi = byte(0xda44);
    const auto a = byte(0xda45), b = byte(0xdb15), counter = byte(0xdb46), reset = byte(0xdb12);
    out.error = "Resource status activity or counters are unowned or unsupported";
    if (byte(0xda1d) != 3 || !activity || !lo || !hi || !a || !b || !counter || !reset
        || (*activity == 0x80 && !((*lo == 0xff && *hi == 3) || (!*hi && !(*lo & ~0x90U))))) return out;
    const bool empty_active = *activity == 0x80 && !*hi && !(*lo & ~0x90U);
    if (empty_active && (*lo & 0x10U)) {
        out.error = "Resource status bit-four handler is not inert";
        // Bit 4 calls $c0c4. Its first comparison returns zero unless
        // byte [$12cc+$19] is 3. No handler effects occur on this branch.
        for (unsigned i = 0; i < 0x10U; ++i)
            if (byte(static_cast<std::uint16_t>(0xc0c4U + i)) != game[0xbfc4U + i]) return out;
        if (byte(0xbf33) != 0xc4 || byte(0xbf34) != 0xc0 || !byte(0x12e5) || byte(0x12e5) == 3)
            return out;
    }
    if (empty_active && (*lo & 0x80U)) {
        out.error = "Resource status bit-seven handler is not inert";
        // Bit 7 calls $c1c7, which scans the pool for object state 2.
        for (unsigned i = 0; i < 0x25U; ++i)
            if (byte(static_cast<std::uint16_t>(0xc1c7U + i)) != game[0xc0c7U + i]) return out;
        if (byte(0xbf39) != 0xc7 || byte(0xbf3a) != 0xc1) return out;
        const auto count_lo = byte(0xda27), count_hi = byte(0xda28);
        const auto base_lo = byte(0x0112), base_hi = byte(0x0113);
        const auto pool_lo = byte(0x0114), pool_hi = byte(0x0115);
        if (!count_lo || !count_hi || !base_lo || !base_hi || !pool_lo || !pool_hi) return out;
        const unsigned count = *count_lo | (static_cast<unsigned>(*count_hi) << 8U);
        const auto base = static_cast<std::uint16_t>(*base_lo | (static_cast<unsigned>(*base_hi) << 8U));
        const auto pool = static_cast<std::uint16_t>(*pool_lo | (static_cast<unsigned>(*pool_hi) << 8U));
        if (count > 32 || !pool) return out;
        for (unsigned i = 0; i < count; ++i) {
            const unsigned at = base + i * 0x50U;
            if (at + 0x1aU > 0xffffU) return out;
            const auto type = initial.read_dos_owned_byte(pool, static_cast<std::uint16_t>(at));
            const auto state = initial.read_dos_owned_byte(pool, static_cast<std::uint16_t>(at + 0x1aU));
            if (!type || !state || (*type && *state == 2)) return out;
        }
    }
    if (empty_active)
        for (unsigned i = 0; i < 0x15U; ++i)
            if (byte(static_cast<std::uint16_t>(0xbf47U + i)) != game[0xbe47U + i]) return out;
    auto memory = initial;
    NativeRuntimeEffectBatch effects{"millennium-resource-status-return-" + std::to_string(memory.revision()),
        true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (*a) put(0xda45, static_cast<std::uint8_t>(*a + 1U));
    if (*b) put(0xdb15, static_cast<std::uint8_t>(*b + 1U));
    auto next = static_cast<std::uint8_t>(*counter + 1U);
    if (next >= 200) { next = 0; put(0xdb12, 0); }
    put(0xdb46, next);
    if (!memory.apply(effects).accepted) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0x7be2; out.checkpoint.next_target = 0;
    if (empty_active) out.checkpoint.ax = 0;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
