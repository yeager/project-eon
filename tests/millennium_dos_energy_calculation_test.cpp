#include "engine/millennium_dos_energy_calculation.hpp"
#include "engine/millennium_dos_energy_source_calculation.hpp"

#include <cassert>

void test_millennium_dos_energy_calculation(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-energy-calculation-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value));
        put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < 0x78U; ++i) put(0x863cU + i, game[0x853cU + i]);
    word(0xda20, 0x12cc); put(0x12e5, 0); word(0x7bfc, 10);
    put(0x12cc + 0x2b, 1); word(0x12cc + 0x28, 4);
    put(0x12cc + 0x3a, 0); word(0x12cc + 0x3c, 5);
    word(0x12cc + 0x34, 0);
    assert(memory.apply(setup).accepted);
    const auto plan = plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c);
    assert(plan.accepted && plan.writes.size() == 4);
    assert(plan.writes[0].offset == 0x12de && plan.writes[0].value == 10 && plan.writes[0].word);
    assert(plan.writes[1].offset == 0x12f7 && plan.writes[1].value == 0 && !plan.writes[1].word);
    assert(plan.writes[2].offset == 0x1300 && plan.writes[2].value == 0x0101);
    assert(plan.writes[3].offset == 0x12e0 && plan.writes[3].value == 7);
    assert(!plan_millennium_dos_energy_calculation(game, memory, cs, 0x863d).accepted);
    // An available source can satisfy the selected target without clearing
    // the active assignment. The marker is preserved when its guard is false.
    setup = {"test-energy-calculation-sufficient", true, {}};
    word(0x12cc + 0x28, 1); word(0x12cc + 0x3c, 2);
    word(0x12cc + 0x34, 1);
    assert(memory.apply(setup).accepted);
    const auto sufficient = plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c);
    assert(sufficient.accepted && sufficient.writes.size() == 2);
    assert(sufficient.writes[1].offset == 0x12e0 && sufficient.writes[1].value == 10);
    // The second marker byte allows the word to be cleared.
    setup = {"test-energy-calculation-marker", true, {}};
    word(0x12cc + 0x34, 0x0101);
    assert(memory.apply(setup).accepted);
    const auto cleared = plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c);
    assert(cleared.accepted && cleared.writes.size() == 3);
    assert(cleared.writes[1].offset == 0x1300 && cleared.writes[1].value == 0
        && cleared.writes[1].word);
    // Completed progress skips target and marker processing entirely.
    setup = {"test-energy-calculation-completed", true, {}};
    put(0x12cc + 0x3a, 100);
    assert(memory.apply(setup).accepted);
    const auto completed = plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c);
    assert(completed.accepted && completed.writes.size() == 2);
    assert(completed.writes[1].offset == 0x12e0 && completed.writes[1].value == 8);
    setup = {"test-energy-calculation-unsupported-source", true, {}};
    put(0x12e5, 1);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_energy_calculation(game, memory, cs, 0x863c).accepted);
    {
        const auto lookup = static_cast<std::uint16_t>(game[0x7afeU] | (game[0x7affU] << 8U));
        setup = {"test-energy-indexed-source", true, {}};
        word(0x7bfe, lookup); word(0x12e2, 0x180); put(0x12f7, 0); put(0x1306, 0);
        word(0x1308, 5); word(0x1300, 0);
        assert(memory.apply(setup).accepted);
        const auto indexed = plan_millennium_dos_energy_source_calculation(game, memory, cs, 0x863c);
        assert(indexed.accepted && indexed.writes.size() == 3);
        const auto output = static_cast<std::uint16_t>((static_cast<std::uint32_t>(lookup) * 0x180U) >> 8U);
        assert(indexed.writes[0].value == output);
        assert(indexed.writes[1].offset == 0x1300 && indexed.writes[2].offset == 0x12e0);
        setup = {"test-energy-indexed-source-detached", true, {}};
        put(0x7bfe, static_cast<std::uint8_t>(lookup ^ 1U));
        assert(memory.apply(setup).accepted);
        assert(!plan_millennium_dos_energy_source_calculation(game, memory, cs, 0x863c).accepted);
    }
}
