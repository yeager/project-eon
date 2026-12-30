#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_return_eon.hpp"

namespace eon {

struct DeuterosPostShipReinitializeEon {
    bool accepted = false;
    std::string error;
    DeuterosPostTimerEon timer;
    std::uint32_t id = 0, mapping = 0, stop_before_address = 0;
};

// $38eb2 restores the saved mapping and ship id. $2fd74 clears the
// selected record when its type is not 9. Stop before $2fdd2, which
// reads the caller's A1-dependent category and can enter further services.
[[nodiscard]] inline DeuterosPostShipReinitializeEon begin_deuteros_post_ship_reinitialize(
    const DeuterosPostTimerEon& returned, const DeuterosPostShipGroupEon& saved,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostShipReinitializeEon out;
    if (!returned.accepted || returned.stop_before_address != 0x38eb2 || returned.index >= 9
        || !saved.accepted || saved.index != returned.index || !saved.id || saved.id > 98
        || saved.mapping >= 160 || read(memory, 0x38cb8, 2) != saved.index
        || read(memory, 0x1965aU + saved.mapping, 1) != 0
        || !matches(memory, 0x38eb2, 0x48, "2c680a0be69de222ca1634be3a419e52526f4d76798b89a576319281dee821e4")
        || !matches(memory, 0x2fd74, 0x120, "f580ccc41650d9a8e779adbb67c3d29de3e57e35c6580d8f1b32264452cb6a38")) {
        out.error = "Post-ship reinitialization lacks its owned caller or source";
        return out;
    }
    const auto ship = 0x13810U + (saved.id - 1U) * 0xf6U;
    const auto busy = read(memory, 0x1a176, 1), type = read(memory, ship + 0xeeU, 1);
    if (!busy || !type || *type == 9 || !memory.read_linear_range(ship, 0xf6)
        || !memory.read_linear_range(0x19722U, 0xacU)) {
        out.error = "Post-ship reinitialization requires an owned non-relocating record";
        return out;
    }
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-post-ship-reinitialize-" + std::to_string(next.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (!*busy) add(0x1c354, W::byte, 2);
    add(0x1c332, W::word, 6);
    add(0x1965aU + saved.mapping, W::byte, saved.id);
    add(0x19722U + saved.mapping, W::byte, 5);
    // $2fd92 clears the record before the subsequent field writes.
    // Runtime batches prohibit overlapping writes, so publish the clear
    // to the private copy first.
    NativeRuntimeEffectBatch clear{"deuteros-post-ship-clear-" + std::to_string(next.revision()), true, {}};
    for (unsigned i = 0; i < 0xf6; ++i)
        clear.effects.push_back({clear.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, ship + i}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0});
    const auto cleared = next.apply(clear);
    if (!cleared.accepted) { out.error = cleared.error; return out; }
    add(ship + 0xef, W::byte, saved.mapping & 0xffU);
    add(ship + 0x7d, W::byte, (saved.id - 1U) & 0xffU);
    add(0x19722U + 0x7bU, W::byte, 1);
    add(ship + 0x83, W::byte, (saved.id - 1U) & 0xffU);
    add(0x19722U + 0x81U, W::byte, 1);
    add(ship + 0xab, W::byte, (saved.id - 1U) & 0xffU);
    add(0x19722U + 0xabU, W::byte, saved.mapping & 0xffU);
    const auto applied = next.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.timer = returned; out.id = saved.id; out.mapping = saved.mapping;
    out.stop_before_address = 0x2fdd2; out.accepted = true;
    memory = std::move(next);
    return out;
}

} // namespace eon
