#include "engine/millennium_dos_energy_plan.hpp"

#include <cassert>

void test_millennium_dos_energy_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-plan-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < 0xa7U; ++i) put(cs, 0x8382U + i, game[0x8282U + i]);
    for (const auto& [start, count] : {std::pair{0x76e8U, 2U}, {0x0bd7U, 8U}, {0x834eU, 0x34U},
             {0x82b7U, 0x1aU}, {0x5b1fU, 0x27U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    put(cs, 0x75a8, 0x0b); word(cs, 0x75a6, 0x3077);
    word(cs, 0xda20, 0x12cc); word(cs, 0x0116, data);
    put(cs, 0x07d8, 0); put(cs, 0xda1f, 0); word(cs, 0x75aa, 0x834e);
    put(cs, 0x12e5, 2);
    for (unsigned i = 0; i < 10; ++i) put(cs, 0x134aU + i, static_cast<std::uint8_t>(i));
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.next_instruction = 0x76e8; sequence.next_target = 0x834e; sequence.cx = 0x834e;
    auto entry = plan_millennium_dos_energy_entry(game, memory, sequence);
    assert(entry.accepted && entry.gx_index == 0x0b && entry.transition_argument == 2
        && entry.transition_returns_immediately);
    sequence.next_target = 0x7e42;
    assert(!plan_millennium_dos_energy_entry(game, memory, sequence).accepted);
    sequence.next_target = sequence.cx = 0x834e;
    // Re-enter with stale presentation metadata from a previous panel visit.
    sequence.energy_phase = 9; sequence.energy_repeat = 3;
    sequence.energy_number_stage = 8; sequence.energy_number_row = 10;
    sequence.energy_number_detail = 4; sequence.energy_number_glyph = 2;
    sequence.energy_drawn.fill(1); sequence.energy_background[0] = {1, 2};
    sequence.energy_number_text_drawn.fill(1); sequence.energy_number_background[0] = {3, 4};
    auto dispatch = advance_millennium_dos_map_local_navigation(game, sequence, memory);
    assert(dispatch.accepted && dispatch.checkpoint.map_energy_panel
        && dispatch.checkpoint.next_instruction == 0x8366 && dispatch.checkpoint.ax == 0x0b);
    assert(!dispatch.checkpoint.energy_phase && !dispatch.checkpoint.energy_repeat
        && !dispatch.checkpoint.energy_number_stage && !dispatch.checkpoint.energy_number_row
        && !dispatch.checkpoint.energy_number_detail && !dispatch.checkpoint.energy_number_glyph
        && !dispatch.checkpoint.energy_drawn[0] && dispatch.checkpoint.energy_background[0].empty()
        && !dispatch.checkpoint.energy_number_text_drawn[0]
        && dispatch.checkpoint.energy_number_background[0].empty());
    assert(memory.apply(dispatch.effects).accepted);
    sequence = dispatch.checkpoint;
    sequence.next_instruction = 0x836a; sequence.next_target = 0x82b7; sequence.ax = 2;
    dispatch = advance_millennium_dos_map_local_navigation(game, sequence, memory);
    assert(dispatch.accepted && dispatch.checkpoint.next_instruction == 0x836d
        && dispatch.checkpoint.next_target == 0x068a && dispatch.checkpoint.ax == 0xd1);
    const auto plan = plan_millennium_dos_energy_panel(game, bank, memory, cs, 0x8382);
    assert(plan.accepted && plan.boundary == 0x83cc && plan.calls.size() == 21);
    using K = MillenniumDosEnergyCallKind;
    for (unsigned i = 0; i < 10; ++i) {
        assert(plan.calls[2U * i].kind == K::position && plan.calls[2U * i].argument == 0x0e07U + 0x100U * i);
        assert(plan.calls[2U * i + 1U].kind == K::decimal_byte && plan.calls[2U * i + 1U].argument == i);
    }
    assert(!plan_millennium_dos_energy_panel(game, bank, memory, cs, 0x8383).accepted);
    setup = {"test-energy-plan-detached", true, {}};
    put(cs, 0x8382, static_cast<std::uint8_t>(game[0x8282] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_energy_panel(game, bank, memory, cs, 0x8382).accepted);
}
