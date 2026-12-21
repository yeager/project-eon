#pragma once

#include "engine/deuteros_amiga_research_turn_mode_entry_eon.hpp"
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
    const auto idle_flags = advance_deuteros_turn_post_queue_flags(complete, idle);
    assert(idle_flags.stop_before_address == 0x23e28);
    const auto set_mode = [](NativeRuntimeMemory& target, std::uint32_t mode) {
        assert(target.apply({"turn-mode-" + std::to_string(mode), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, mode}}}).accepted);
    };
    auto zero = idle;
    set_mode(zero, 0);
    const auto zero_dispatch = advance_deuteros_turn_mode_dispatch(idle_flags, zero);
    assert(zero_dispatch.accepted && zero_dispatch.stop_before_address == 0x23e40 && !zero_dispatch.target);
    auto research = idle;
    set_mode(research, 5);
    const auto research_dispatch = advance_deuteros_turn_mode_dispatch(idle_flags, research);
    assert(research_dispatch.accepted && research_dispatch.stop_before_address == 0x23e3e
        && research_dispatch.target == 0x252d0);
    auto entry_memory = research;
    assert(entry_memory.apply({"turn-entry-pointer", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d24},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x19dfc}}}).accepted);
    set(entry_memory, "turn-entry-flag", 0x1f98c, 1);
    const auto entry = advance_deuteros_research_turn_mode_entry(research_dispatch, entry_memory);
    assert(entry.accepted && entry.status_pointer == 0x19dfc && entry.saved_a0 == 0x19dfc
        && entry.d0 == 0xd27 && entry.stop_before_address == 0x252e4 && read(entry_memory, 0x1f98c, 1) == 0);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    assert(entry_memory.apply({"turn-entry-display", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f168},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, display.display_base}}}).accepted);
    set(entry_memory, "turn-entry-text-mode", 0x1f98e, 0);
    auto invalid_display = display;
    invalid_display.display_base = 0x5f000;
    const auto position_revision = entry_memory.revision();
    assert(!advance_deuteros_research_turn_text_position(entry, invalid_display, entry_memory).accepted
        && entry_memory.revision() == position_revision);
    const auto position = advance_deuteros_research_turn_text_position(entry, display, entry_memory);
    assert(position.accepted && position.coordinate == 0xd27 && position.offset == 0x186d
        && position.cursor == 0x5186d && position.stop_before_address == 0x252ea
        && read(entry_memory, 0x1faec, 2) == 0xd27 && read(entry_memory, 0x1f974, 4) == 0x5186d);
    auto broken_entry = research;
    set(broken_entry, "turn-entry-code-damaged", 0x252d0, *read(broken_entry, 0x252d0, 1) ^ 1U);
    const auto broken_revision = broken_entry.revision();
    assert(!advance_deuteros_research_turn_mode_entry(research_dispatch, broken_entry).accepted
        && broken_entry.revision() == broken_revision);
    auto invalid_mode = idle;
    set_mode(invalid_mode, 20);
    assert(!advance_deuteros_turn_mode_dispatch(idle_flags, invalid_mode).accepted);
    auto damaged_table = research;
    set(damaged_table, "turn-mode-table-damaged", 0x22d36, 1);
    assert(!advance_deuteros_turn_mode_dispatch(idle_flags, damaged_table).accepted);
    auto wrong_caller = idle_flags;
    wrong_caller.stop_before_address = 0x23e12;
    const auto revision_before_dispatch = research.revision();
    assert(!advance_deuteros_turn_mode_dispatch(wrong_caller, research).accepted);
    assert(research.revision() == revision_before_dispatch);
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
