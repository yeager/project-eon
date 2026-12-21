#pragma once

#include "engine/deuteros_amiga_callback_action_no_change_eon.hpp"

#include <cassert>

namespace eon::test {

inline void check_deuteros_amiga_action_no_change(const DeuterosAmigaActionResumeEonCheckpoint&,
    const DeuterosAmigaGraphicsEonCheckpoint&, const NativeRuntimeMemory&);

inline void check_deuteros_amiga_action_no_change_fixture(const NativeRuntimeMemory& original) {
    auto memory = original;
    NativeRuntimeEffectBatch setup{"test-action-no-change", true, {}};
    const auto put = [&setup](std::uint32_t at, MemoryTransferElementWidth width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    put(0x222be, Width::byte, 0); put(0x1be86, Width::byte, 1);
    put(0x19d48, Width::byte, 12); put(0x19d1a, Width::byte, 0);
    put(0x1be88, Width::longword, 0x8000000c); put(0x1be8c, Width::longword, 0xf2);
    put(0x1ffd4, Width::word, 0); put(0x1ee16, Width::byte, 0); put(0x1ffd8, Width::byte, 1);
    assert(memory.apply(setup).accepted);
    DeuterosAmigaActionResumeEonCheckpoint resume;
    resume.generation = resume.host_event_count = 1;
    resume.stop_before_address = 0x22390; resume.eon_applied = true;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    check_deuteros_amiga_action_no_change(resume, graphics, memory);
}

// Call at the live action-resume boundary with its owned memory. The copies
// keep the input-wait checks from modifying the running session.
inline void check_deuteros_amiga_action_no_change(
    const DeuterosAmigaActionResumeEonCheckpoint& resume,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto revision = memory.revision();
    const auto mode = advance_deuteros_amiga_action_no_change_mode(resume, graphics, memory);
    assert(mode.accepted && mode.stop_before_address == 0x2239e);
    assert(mode.generation == resume.generation && mode.host_event_count == resume.host_event_count);
    assert(read(memory, 0x1be88, 4) == mode.value && read(memory, 0x1be8c, 4) == mode.detail);
    assert(memory.revision() == revision);

    auto invalid_resume = resume;
    invalid_resume.original_execution_observed = true;
    assert(!advance_deuteros_amiga_action_no_change_mode(invalid_resume, graphics, memory).accepted);
    invalid_resume = resume;
    invalid_resume.generation = 0;
    assert(!advance_deuteros_amiga_action_no_change_mode(invalid_resume, graphics, memory).accepted);

    auto copy = memory;
    const auto input = read(copy, 0x1ffd4, 2), bypass = read(copy, 0x1ee16, 1);
    const auto sprite = read(copy, 0x1ffd8, 1);
    assert(input && bypass && sprite);
    const auto wait = advance_deuteros_amiga_action_no_change_input(mode, std::nullopt,
        mode.host_event_count, copy);
    assert(wait.accepted && wait.checkpoint.eon_applied);
    if (!*bypass && (*input & 3U)) {
        assert(wait.checkpoint.waiting_for_release && wait.checkpoint.stop_before_address == 0x1f3ea);
        assert(!advance_deuteros_amiga_action_no_change_input(mode, wait.checkpoint,
            mode.host_event_count, copy).accepted);
    } else {
        assert(wait.checkpoint.stop_before_address == (!*sprite ? 0x20238U
            : (*input & 2U) ? 0x223bcU : 0x223f0U));
    }
    auto invalid_mode = mode;
    invalid_mode.accepted = false;
    assert(!advance_deuteros_amiga_action_no_change_input(invalid_mode, std::nullopt,
        mode.host_event_count, copy).accepted);
}

} // namespace eon::test
