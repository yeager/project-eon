#pragma once

#include "engine/deuteros_amiga_research_ship_scan_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_ship_scan_resume(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "resume-research-mode", 0x232de, Width::byte, 1);
    for (unsigned i = 0; i < 98; ++i) {
        const auto ship = 0x13810U + i * 0xf6U;
        const auto suffix = std::to_string(i);
        set(memory, "resume-research-word-" + suffix, ship, Width::word, 0);
        set(memory, "resume-research-stage-" + suffix, ship + 3U, Width::byte, 0);
        set(memory, "resume-research-flags-" + suffix, ship + 0xf1U, Width::byte, 0);
    }
    const auto last_ship = 0x13810U + 97U * 0xf6U;
    set(memory, "resume-research-first", 0x13810, Width::word, 0x8000);
    set(memory, "resume-research-first-stage", 0x13813, Width::byte, 1);
    set(memory, "resume-research-first-fraction", 0x13815, Width::byte, 0);
    set(memory, "resume-research-skip", 0x13810 + 2 * 0xf6 + 3, Width::byte, 1);
    set(memory, "resume-research-skip-flag", 0x13810 + 2 * 0xf6 + 0xf1, Width::byte, 0x80);
    set(memory, "resume-research-last", last_ship, Width::word, 0x8000);
    set(memory, "resume-research-last-stage", last_ship + 3, Width::byte, 1);
    set(memory, "resume-research-last-fraction", last_ship + 5, Width::byte, 0);
    DeuterosResearchSkillDisplayEon previous;
    previous.accepted = true; previous.generation = 1; previous.pulse = 2; previous.stop_before_address = 0x23602;
    const auto first = advance_deuteros_research_ship_scan(previous, memory);
    if (!first.accepted || first.index != 0) throw std::runtime_error("first ship not found");
    const auto tick = advance_deuteros_research_ship_status_tick(first, memory);
    if (!tick.accepted || tick.stop_before_address != 0x2363c) throw std::runtime_error("first tick failed");
    auto corrupt = memory;
    set(corrupt, "resume-research-corrupt", 0x2363c, Width::byte, *read(corrupt, 0x2363c, 1) ^ 1U);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_ship_scan_resume(tick, corrupt).accepted && corrupt.revision() == revision);
    const auto last = advance_deuteros_research_ship_scan_resume(tick, memory);
    assert(last.accepted && last.ship_found && last.index == 97 && last.dbra_count == 0
        && last.stop_before_address == 0x23638);
    const auto last_tick = advance_deuteros_research_ship_status_tick(last, memory);
    if (!last_tick.accepted) throw std::runtime_error(last_tick.error);
    const auto done = advance_deuteros_research_ship_scan_resume(last_tick, memory);
    assert(done.accepted && !done.ship_found && done.index == 98 && done.dbra_count == 0xffff
        && done.stop_before_address == 0x23648);
}
} // namespace eon::test
