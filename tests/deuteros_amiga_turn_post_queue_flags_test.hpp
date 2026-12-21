#pragma once

#include "engine/deuteros_amiga_turn_post_queue_flags_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_queue_flags(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    for (const auto at : {0x1c2d2U, 0x1c2d4U, 0x1c354U, 0x1c378U, 0x1c372U, 0x1c37eU, 0x1c2d7U, 0x376c0U})
        set(memory, "flags-init-" + std::to_string(at), at, 0);
    DeuterosTurnPostQueueCompleteEon complete;
    complete.accepted = true; complete.stop_before_address = 0x23d7e;
    auto idle = memory;
    assert(advance_deuteros_turn_post_queue_flags(complete, idle).stop_before_address == 0x23e28);
    auto first = memory;
    set(first, "flags-first", 0x1c2d2, 1);
    assert(advance_deuteros_turn_post_queue_flags(complete, first).stop_before_address == 0x23d86);
    auto second = memory;
    set(second, "flags-second", 0x1c2d4, 1);
    assert(advance_deuteros_turn_post_queue_flags(complete, second).stop_before_address == 0x23d98);
    auto third = memory;
    set(third, "flags-third", 0x1c354, 1);
    assert(advance_deuteros_turn_post_queue_flags(complete, third).stop_before_address == 0x23db2);
    assert(read(third, 0x1c354, 1) == 0);
    auto fourth = memory;
    set(fourth, "flags-fourth", 0x1c378, 1);
    set(fourth, "flags-phase", 0x376c0, 3);
    assert(advance_deuteros_turn_post_queue_flags(complete, fourth).stop_before_address == 0x23de0);
    assert(read(fourth, 0x376c0, 1) == 4 && read(fourth, 0x1c378, 1) == 0);
    auto phase = memory;
    set(phase, "flags-phase-queue", 0x1c378, 2);
    assert(advance_deuteros_turn_post_queue_flags(complete, phase).stop_before_address == 0x23e28);
    assert(read(phase, 0x376c0, 1) == 1 && read(phase, 0x1c378, 1) == 2);
    auto gate = memory;
    set(gate, "flags-gate", 0x1c372, 1);
    assert(advance_deuteros_turn_post_queue_flags(complete, gate).stop_before_address == 0x23dfa);
    assert(read(gate, 0x1c372, 1) == 2);
    auto timer = memory;
    set(timer, "flags-timer", 0x1c37e, 1);
    assert(advance_deuteros_turn_post_queue_flags(complete, timer).stop_before_address == 0x23e12);
    assert(read(timer, 0x1c37e, 1) == 0);
    auto last = memory;
    set(last, "flags-last", 0x1c2d7, 1);
    assert(advance_deuteros_turn_post_queue_flags(complete, last).stop_before_address == 0x23e22);
    auto damaged = memory;
    set(damaged, "flags-damaged", 0x23d7e, *read(damaged, 0x23d7e, 1) ^ 1U);
    const auto revision = damaged.revision();
    assert(!advance_deuteros_turn_post_queue_flags(complete, damaged).accepted && damaged.revision() == revision);
}
} // namespace eon::test
