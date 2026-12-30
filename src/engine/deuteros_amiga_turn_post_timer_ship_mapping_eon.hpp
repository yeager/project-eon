#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_group_reset_eon.hpp"

namespace eon {

// $36078 updates the group bit and ship category before the conditional
// $36210 subcall. The latter remains a separate service boundary.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_mapping(
    const DeuterosPostShipGroupEon& group, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostShipGroupEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!group.accepted || group.stop_before_address != 0x36078 || group.index >= 9 || group.group >= 9
        || !group.id || group.id > 98 || read(memory, 0x38cb8, 2) != group.index
        || read(memory, 0x1c270U + group.index * 2U, 2) != group.mapping
        || read(memory, 0x1965aU + group.mapping, 1) != group.id
        || !matches(memory, 0x36078, 0x84, "8d6efd0de3919f8f935dab59b673f7a03145b78edb42c4581abfa364aae13554"))
        return reject("Post-ship mapping lacks its owned caller or source");
    const auto bit = group.id - 1U;
    const auto mask_at = 0x13024U + group.group * 2U;
    const auto subtype = read(memory, 0x13810U + bit * 0xf6U + 0xefU, 1);
    if (!subtype) return reject("Post-ship subtype is unowned");
    const auto category_at = 0x19722U + *subtype;
    const auto category = read(memory, category_at, 1);
    if (!category) return reject("Post-ship category is unowned");
    const auto updated = *category < 3 ? *category : *category < 5 ? *category - 2U : 1U;
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-post-ship-mapping-" + std::to_string(next.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (!group.active_bit_was_set) {
        const auto mask = read(next, mask_at, 2);
        const auto first = read(next, 0x19646U + group.group * 2U, 2);
        if (!mask || !first)
            return reject("Post-ship group mask or bit is unowned");
        // BCLR has a data-register destination ($36096), so its bit
        // number is reduced modulo 32. Only the low word is stored.
        const auto local_bit = (bit - *first) & 31U;
        add(mask_at, W::word, local_bit < 16 ? *mask & ~(1U << local_bit) : *mask);
    }
    add(category_at, W::byte, updated);
    const auto status = read(next, 0x1a376U + bit * 24U + 3U, 1);
    const auto kind = read(next, 0x1a376U + bit * 24U + 2U, 1);
    if (!status || !kind) return reject("Post-ship status record is unowned");
    const bool call = *status && (updated || *kind == 4 || *kind == 5);
    const auto applied = next.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = group; out.stop_before_address = call ? 0x36210 : 0x360fe;
    memory = std::move(next);
    return out;
}

} // namespace eon
