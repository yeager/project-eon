#pragma once

#include "engine/deuteros_amiga_research_turn_status_eon.hpp"

#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_research_turn_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto fixture = original;
    // Controlled state exercises the original code with a known carry.
    const auto set = [](NativeRuntimeMemory& memory, std::string id,
        std::initializer_list<std::pair<std::uint32_t, std::uint32_t>> bytes) {
        NativeRuntimeEffectBatch batch{std::move(id), true, {}};
        for (const auto& [address, value] : bytes)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
        assert(memory.apply(batch).accepted);
    };
    set(fixture, "research-turn-test-state", {{0x19dfc, 0}, {0x19dfd, 1}, {0x19dff, 1},
        {0x19e56, 20}, {0x19e57, 1}, {0x19e78, 16}, {0x19e79, 250},
        {0x197c2, 2}, {0x197c4, 200}});
    auto damaged = fixture;
    const auto opcode = read(damaged, 0x2364a, 1);
    assert(opcode);
    set(damaged, "research-turn-test-damage", {{0x2364a, *opcode ^ 1U}});
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_research_turn_status(1, 1, damaged).accepted
        && damaged.checksum() == checksum);
    auto completion = fixture;
    const auto progressed = advance_deuteros_amiga_research_turn_status(1, 1, fixture);
    assert(progressed.accepted && progressed.stop_before_address == 0x2376a
        && progressed.status == 2 && progressed.progress == 31 && progressed.fraction == 9);
    assert(read(fixture, 0x19e56, 1) == 31 && read(fixture, 0x19e79, 1) == 9
        && read(fixture, 0x19dfe, 1) == 2 && read(fixture, 0x19e00, 1) == 31);
    set(completion, "research-turn-test-completion", {{0x19e56, 95}});
    const auto boundary = advance_deuteros_amiga_research_turn_status(1, 2, completion);
    assert(boundary.accepted && boundary.stop_before_address == 0x236e6
        && read(completion, 0x19e56, 1) == 95 && read(completion, 0x19e79, 1) == 9);
    auto idle = original;
    set(idle, "research-turn-test-idle", {{0x19dff, 0}});
    const auto none = advance_deuteros_amiga_research_turn_status(1, 3, idle);
    assert(none.accepted && none.status == 0 && read(idle, 0x19dfe, 1) == 0);
}
} // namespace eon::test
