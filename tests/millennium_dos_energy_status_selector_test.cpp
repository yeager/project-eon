#include "engine/millennium_dos_energy_status_selector_eon.hpp"

#include <cassert>

void test_millennium_dos_energy_status_selector(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-status-selector", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x76dfU, 10U}, {0xd104U, 0x24U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}, {0x7339U, 0x48U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x120, 1); put(0x121, 1); put(0x122, 4); put(0x07d8, 0);
    put(0xd0c7, 4); put(0xd0c8, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0x76e5; prior.next_target = 0xd104; prior.cx = 0x834e;
    prior.status_video_segment = 0xa000;
    const auto result = resume_millennium_dos_energy_status_selector(game, prior, memory);
    assert(result.accepted && result.effects.effects.empty() && result.checkpoint.ax == 0x104
        && result.checkpoint.next_instruction == 0x76e8 && result.checkpoint.next_target == 0x834e);
    setup = {"test-energy-status-selector-external", true, {}};
    put(0x121, 0);
    assert(memory.apply(setup).accepted);
    const auto first = resume_millennium_dos_energy_status_selector(game, prior, memory);
    assert(first.accepted && first.checkpoint.energy_status_selector_phase == 1
        && first.checkpoint.next_instruction == 0x0129 && first.checkpoint.next_target == 0x91
        && first.checkpoint.ax == 0x13 && first.effects.effects.size() == 1);
    assert(memory.apply(first.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xd0c7) == 1
        && memory.read_dos_owned_byte(cs, 0xd0c8) == 0);
    assert(!resume_millennium_dos_energy_status_selector(game, first.checkpoint, memory).accepted);
    assert(!finish_millennium_dos_energy_status_selector_sound(game, first.checkpoint, memory, {}, 0).accepted);
    setup = {"test-completed-research-selector", true, {}};
    put(0x75aa, 0x19); put(0x75ab, 0x9d); put(0xd0c7, 6); put(0xd0c8, 1);
    assert(memory.apply(setup).accepted);
    auto completed = prior;
    completed.cx = 0x9d19;
    const auto research = resume_millennium_dos_energy_status_selector(game, completed, memory);
    assert(research.accepted && research.checkpoint.energy_status_selector_phase == 1
        && research.checkpoint.next_instruction == 0x0129 && research.checkpoint.cx == 0x9d19);
    auto enabled_video = memory;
    setup = {"test-completed-research-video-disabled", true, {}};
    put(0x121, 1);
    assert(enabled_video.apply(setup).accepted);
    const auto direct = resume_millennium_dos_energy_status_selector(game, completed, enabled_video);
    assert(direct.accepted && direct.checkpoint.next_instruction == 0x76e8
        && direct.checkpoint.next_target == 0x9d19 && direct.checkpoint.ax == 0x106
        && direct.checkpoint.map_navigation);
    setup = {"test-map-reset-inherited-selector", true, {}};
    for (unsigned i = 0; i < 0x23U; ++i) put(0x7f75U + i, game[0x7e75U + i]);
    assert(enabled_video.apply(setup).accepted);
    assert(memory.apply(setup).accepted);
    auto reset = completed; reset.cx = 0x7f75;
    const auto reset_request = resume_millennium_dos_energy_status_selector(game, reset, enabled_video);
    assert(reset_request.accepted && reset_request.checkpoint.next_instruction == 0x76e8
        && reset_request.checkpoint.next_target == 0x7f75 && reset_request.checkpoint.ax == 0x106);
    const auto reset_video = resume_millennium_dos_energy_status_selector(game, reset, memory);
    assert(reset_video.accepted && reset_video.checkpoint.energy_status_selector_phase == 1
        && reset_video.checkpoint.next_instruction == 0x0129);
    setup = {"test-research-reentry-selector", true, {}};
    put(0x75aa, 0xb0); put(0x75ab, 0x7f);
    for (unsigned i = 0; i < 0x11U; ++i) put(0x7fb0U + i, game[0x7eb0U + i]);
    assert(enabled_video.apply(setup).accepted);
    assert(memory.apply(setup).accepted);
    auto reentry = completed; reentry.cx = 0x7fb0;
    const auto reentry_direct = resume_millennium_dos_energy_status_selector(game, reentry, enabled_video);
    const auto reentry_video = resume_millennium_dos_energy_status_selector(game, reentry, memory);
    assert(reentry_direct.accepted && reentry_direct.checkpoint.next_target == 0x7fb0);
    assert(reentry_video.accepted && reentry_video.checkpoint.energy_status_selector_phase == 1);
    setup = {"test-f9-inherited-selector", true, {}};
    put(0x75aa, 0x39); put(0x75ab, 0x73);
    assert(enabled_video.apply(setup).accepted);
    assert(memory.apply(setup).accepted);
    auto hour = completed; hour.cx = 0x7339;
    const auto hour_direct = resume_millennium_dos_energy_status_selector(game, hour, enabled_video);
    const auto hour_video = resume_millennium_dos_energy_status_selector(game, hour, memory);
    assert(hour_direct.accepted && hour_direct.checkpoint.next_target == 0x7339);
    assert(hour_video.accepted && hour_video.checkpoint.energy_status_selector_phase == 1
        && hour_video.checkpoint.next_instruction == 0x0129);
    setup = {"test-completed-research-selector-detached", true, {}};
    put(0x75aa, 0x18);
    assert(memory.apply(setup).accepted);
    assert(!resume_millennium_dos_energy_status_selector(game, completed, memory).accepted);
    assert(!resume_millennium_dos_energy_status_selector(game, hour, memory).accepted);
}
