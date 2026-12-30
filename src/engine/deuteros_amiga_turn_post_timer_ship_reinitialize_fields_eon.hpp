#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_reinitialize_eon.hpp"

namespace eon {

// $2fdd2 replaces A1 with $19722. D2 is the saved id minus one
// from $2fdac; $2fdd8 reads that category entry, not the ship subtype.
[[nodiscard]] inline DeuterosPostShipReinitializeEon finish_deuteros_post_ship_reinitialize_fields(
    const DeuterosPostShipReinitializeEon& prefix, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostShipReinitializeEon out;
    if (!prefix.accepted || prefix.stop_before_address != 0x2fdd2 || !prefix.id || prefix.id > 98
        || prefix.mapping >= 160 || !matches(memory, 0x2fdd2, 0xc0,
            "e45714fa15f7a12bd24e7a37f364ea6342d0bd0e9f38e6f8d706ce0064f3486a")) {
        out.error = "Post-ship fields lack their owned caller or source";
        return out;
    }
    const auto ship = 0x13810U + (prefix.id - 1U) * 0xf6U;
    const auto category = read(memory, 0x19722U + prefix.id - 1U, 1);
    if (!category || !memory.read_linear_range(ship, 0xf6) || !*category
        || !read(memory, 0x1bf38U + prefix.mapping * 2U, 2)) {
        out.error = "Post-ship fields require an owned nonzero category and colour";
        return out;
    }
    // The newly cleared ship has byte +5 zero. $2fe0e therefore
    // selects status record zero whenever the category is nonzero.
    const auto status = read(memory, 0x1a379U, 1);
    if (!status) { out.error = "Post-ship category status is unowned"; return out; }
    const auto mask = 15U | (*status ? 16U : 0U);
    const auto state = *category;
    const auto colour = *read(memory, 0x1bf38U + prefix.mapping * 2U, 2);
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-post-ship-fields-" + std::to_string(next.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(ship + 0x8c, W::word, 0xffff);
    if (state >= 5) add(ship + 0x8e, W::word, 0);
    add(ship + 0xf0, W::byte, state);
    add(0x1305eU + (prefix.id - 1U) * 2U, W::word, mask);
    add(ship + 0x90, W::word, colour);
    const auto applied = next.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = prefix; out.stop_before_address = 0x38ef0;
    memory = std::move(next);
    return out;
}

} // namespace eon
