#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_remove_eon.hpp"

namespace eon {

// $36188 ignores zero or negative low-byte ids. For a positive id it
// clears the matching selection and updates the eight-byte queue record.
// The display command at $36200 remains a separate service.
[[nodiscard]] inline DeuterosPostShipGroupEon advance_deuteros_post_ship_remove_queue(
    const DeuterosPostShipGroupEon& group, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostShipGroupEon out;
    const auto reject = [&out](const char* error) { out.error = error; return out; };
    if (!group.accepted || group.stop_before_address != 0x3625c || !group.id || group.id > 98
        || !matches(memory, 0x36188, 0x88, "72e2d1eb16a3b32a28c7c38fa0ae46cf67c14f4e450f5607586156a395b0e1d8"))
        return reject("Post-ship queue removal lacks its owned caller or source");
    const auto queue = 0x197c2U + (group.id - 1U) * 8U;
    const auto selection = read(memory, 0x1c374, 2);
    const auto bitmap_at = 0x137f7U + ((group.id - 1U) >> 3U);
    const auto bitmap = read(memory, bitmap_at, 1);
    if (!selection || !bitmap || !memory.read_linear_range(queue, 8))
        return reject("Post-ship queue removal state is unowned");
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-post-ship-remove-queue-" + std::to_string(next.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (*selection == group.id) add(0x1c374, W::word, 0);
    add(queue + 7U, W::byte, 5);
    add(bitmap_at, W::byte, *bitmap & ~(1U << ((group.id - 1U) & 7U)));
    const auto applied = next.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = group; out.stop_before_address = 0x36200;
    memory = std::move(next);
    return out;
}

} // namespace eon
