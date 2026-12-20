#pragma once

#include "engine/deuteros_amiga_research_idle_clock_resume_eon.hpp"
#include <cassert>

namespace eon::test {
// A private fixture of an already admitted UI loop; never modify live state.
inline void check_deuteros_research_idle_clock_resume(
    const DeuterosAmigaResearchHoverLoopEon& loop, const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    auto next_hit = hit;
    const auto set = [&](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
        assert(memory.apply({"idle-clock-fixture-" + std::to_string(at), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(0x20291, MemoryTransferElementWidth::byte, 1);
    set(0x137f6, MemoryTransferElementWidth::byte, 0);
    set(0x1ffd4, MemoryTransferElementWidth::word, 0);
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = selected.generation; clock.pulse = 1;
    clock.counter_after = *read(memory, 0x20278, 4);
    const auto checksum = memory.checksum(), sequence = next_hit.last_sequence();
    auto paused = clock; paused.period_wrapped = false;
    assert(!resume_deuteros_research_idle_clock(paused, loop, selected, next_hit,
        profile, stage, destination, memory).accepted);
    assert(memory.checksum() == checksum && next_hit.last_sequence() == sequence);
    const auto result = resume_deuteros_research_idle_clock(clock, loop, selected, next_hit,
        profile, stage, destination, memory);
    assert(result.accepted && result.pause.stop_before_address == 0x4057a
        && result.loop.queue_empty && read(memory, 0x20291, 1) == 0
        && next_hit.last_sequence() == sequence + 1U);
}
} // namespace eon::test
