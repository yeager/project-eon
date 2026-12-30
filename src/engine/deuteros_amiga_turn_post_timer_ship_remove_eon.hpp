#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_mapping_eon.hpp"

namespace eon {

// $36210 clears the status record's active byte and removes bit four
// from its group masks before invoking the record cleanup services.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_remove_prefix(
    const DeuterosPostShipGroupEon& group, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostShipGroupEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!group.accepted || group.stop_before_address != 0x36210 || group.index >= 9
        || !group.id || group.id > 98 || read(memory, 0x38cb8, 2) != group.index
        || read(memory, 0x1c270U + group.index * 2U, 2) != group.mapping
        || read(memory, 0x1965aU + group.mapping, 1) != group.id
        || !matches(memory, 0x36210, 0x4c, "0c793b91e9f5ae2ee6b4cb1aae2afb1507e27401165c2bdda2ed74e4032049ca"))
        return reject("Post-ship removal lacks its owned caller or source");
    const auto record = 0x1a376U + (group.id - 1U) * 24U;
    const auto status = read(memory, record + 3U, 1), mask = read(memory, 0x1305eU + (group.id - 1U) * 2U, 2);
    if (!status || !mask) return reject("Post-ship removal record is unowned");
    const auto first_mask = read(memory, 0x1301e, 2);
    if (!first_mask) return reject("Post-ship removal global mask is unowned");
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-post-ship-remove-" + std::to_string(next.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(record + 3U, W::byte, 0);
    if (group.id == 1) add(0x1301e, W::word, *first_mask & ~16U);
    add(0x1305eU + (group.id - 1U) * 2U, W::word, *mask & ~16U);
    const auto applied = next.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = group; out.stop_before_address = 0x3625c; memory = std::move(next);
    return out;
}

} // namespace eon
