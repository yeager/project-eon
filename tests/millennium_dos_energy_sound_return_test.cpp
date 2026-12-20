#include "engine/millennium_dos_energy_sound_return_eon.hpp"
#include "engine/millennium_dos_research_panel_sound.hpp"

#include <cassert>
#include <stdexcept>

void test_millennium_dos_energy_sound_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video, std::span<const std::uint8_t> sound,
    eon::MillenniumDosVideoDriverKind kind) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, vs = 0x6000, ss = 0x7000, slot = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-sound-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x842bU, 0x11U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [start, count] : {std::pair{0x127U, 3U},
             kind == MillenniumDosVideoDriverKind::mcga ? std::pair{0x908U, 10U} : std::pair{0xd37U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(vs, start + i, video[start + i]);
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < count; ++i) put(ss, start + i, sound[start + i]);
    put(cs, 0x121, 0); put(cs, 0x7d8, 0); put(cs, 0xd0c7, 0); put(cs, 0xd0c8, 0);
    put(ss, 0xcd, 1); put(ss, 0x71, 1);
    put(ss, 0x72, 0); put(ss, 0x73, 0); put(ss, 0x74, 0); put(ss, 0x75, 0x80);
    put(slot, 1, 0);
    if (kind == MillenniumDosVideoDriverKind::mcga) put(vs, 0x1e5, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_energy_panel = true;
    prior.energy_phase = 9; prior.energy_number_stage = 8; prior.next_instruction = 0x842b;
    assert(!finish_millennium_dos_energy_sound(game, prior, memory, sound, ss).accepted);
    const auto prep = prepare_millennium_dos_energy_sound(game, prior, memory);
    assert(prep.accepted && prep.checkpoint.next_instruction == 0x0129
        && prep.checkpoint.next_target == 0x91 && memory.apply(prep.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xd0c7) == 4 && memory.read_dos_owned_byte(cs, 0xd0c8) == 1);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true;
    vga.current_mode = kind == MillenniumDosVideoDriverKind::mcga ? 0x13 : 0x0e;
    const auto retrace = advance_millennium_dos_energy_sound_retrace(
        game, prep.checkpoint, memory, video, vs, kind, vga);
    assert(retrace.accepted && retrace.checkpoint.next_instruction == 0xcf98
        && retrace.checkpoint.next_target == 0x95);
    auto done = finish_millennium_dos_energy_sound(game, retrace.checkpoint, memory, sound, ss);
    assert(done.accepted && done.checkpoint.next_instruction == 0x8431 && !done.checkpoint.next_target);
    setup = {"test-energy-sound-active", true, {}};
    put(slot, 1, 1);
    assert(memory.apply(setup).accepted);
    assert(!finish_millennium_dos_energy_sound(game, retrace.checkpoint, memory, sound, ss).accepted);
    setup = {"test-energy-sound-disabled", true, {}};
    put(cs, 0x121, 1); put(cs, 0xd0c7, 0); put(cs, 0xd0c8, 0);
    assert(memory.apply(setup).accepted);
    const auto skipped = prepare_millennium_dos_energy_sound(game, prior, memory);
    assert(skipped.accepted && skipped.checkpoint.next_instruction == 0x8431 && !skipped.checkpoint.next_target);
    assert(!advance_millennium_dos_energy_sound_retrace(
        game, skipped.checkpoint, memory, video, vs, kind, vga).accepted);

    setup = {"test-research-panel-sound-source", true, {}};
    for (unsigned i = 0; i < 0x11; ++i) put(cs, 0x7fc7U + i, game[0x7ec7U + i]);
    for (const auto& [start, count] : {std::pair{0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(cs, 0x121, 0); put(cs, 0xd0c7, 0); put(cs, 0xd0c8, 0); put(slot, 1, 0);
    assert(memory.apply(setup).accepted);
    prior = {};
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_research_panel = true;
    prior.next_instruction = 0x7fcd; prior.next_target = 0xd0c9; prior.ax = 0x106;
    const auto panel = prepare_millennium_dos_research_panel_live_sound(game, prior, memory);
    if (!panel.accepted) throw std::runtime_error(panel.error);
    assert(panel.accepted && panel.checkpoint.next_instruction == 0x129 && panel.checkpoint.next_target == 0x91);
    assert(memory.apply(panel.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xd0c7) == 6 && memory.read_dos_owned_byte(cs, 0xd0c8) == 1);
    const auto panel_retrace = advance_millennium_dos_energy_sound_retrace(
        game, panel.checkpoint, memory, video, vs, kind, vga, false, false, false, true);
    assert(panel_retrace.accepted && panel_retrace.checkpoint.next_instruction == 0xcf98);
    assert(!finish_millennium_dos_energy_sound(game, panel_retrace.checkpoint, memory, sound, ss).accepted);
    const auto panel_done = finish_millennium_dos_energy_sound(
        game, panel_retrace.checkpoint, memory, sound, ss, nullptr, false, false, false, true);
    assert(panel_done.accepted && panel_done.checkpoint.next_instruction == 0x7fd0
        && panel_done.checkpoint.next_target == 0xbd7);
    setup = {"test-research-panel-sound-disabled", true, {}};
    put(cs, 0x121, 1);
    assert(memory.apply(setup).accepted);
    const auto panel_skipped = prepare_millennium_dos_research_panel_live_sound(game, prior, memory);
    assert(panel_skipped.accepted && panel_skipped.checkpoint.next_instruction == 0x7fd0
        && panel_skipped.checkpoint.next_target == 0xbd7);
}
