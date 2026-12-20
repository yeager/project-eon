#pragma once

#include "engine/deuteros_amiga_research_ship_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_ship_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    for (unsigned i = 0; i < 98; ++i) {
        const auto ship = 0x13810U + i * 0xf6U;
        const auto suffix = std::to_string(i);
        set(memory, "research-scan-word-" + suffix, ship, Width::word, 0);
        set(memory, "research-scan-stage-" + suffix, ship + 3U, Width::byte, 0);
        set(memory, "research-scan-flags-" + suffix, ship + 0xf1U, Width::byte, 0);
    }
    DeuterosResearchSkillDisplayEon previous;
    previous.accepted = true; previous.generation = 1; previous.pulse = 2; previous.stop_before_address = 0x23602;
    auto empty = memory;
    const auto done = advance_deuteros_research_ship_scan(previous, empty);
    assert(done.accepted && !done.ship_found && done.index == 98 && done.stop_before_address == 0x23648
        && read(empty, 0x232de, 1) == 1);
    set(memory, "research-scan-skip-stage", 0x13813, Width::byte, 1);
    set(memory, "research-scan-skip-flag", 0x13901, Width::byte, 0x80);
    const auto ship = 0x13810U + 3U * 0xf6U;
    set(memory, "research-scan-active", ship, Width::word, 0x8000);
    auto corrupt = memory;
    set(corrupt, "research-scan-corrupt", 0x23602, Width::byte, *read(corrupt, 0x23602, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_ship_scan(previous, corrupt).accepted && corrupt.revision() == revision);
    const auto found = advance_deuteros_research_ship_scan(previous, memory);
    assert(found.accepted && found.ship_found && found.index == 3 && found.ship_address == ship
        && found.dbra_count == 94 && found.stop_before_address == 0x23638 && read(memory, 0x232de, 1) == 1);
}
} // namespace eon::test
