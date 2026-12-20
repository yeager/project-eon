#include "engine/millennium_dos_research_secondary_start.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_start(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, project = 0x39;
    constexpr unsigned record = 0x281bU + project;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-start-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9fc2U, 0x1fU}, {0x4d36U, 0x0aU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda20, 0xcc); put(0xda21, 0x12);
    put(0x1300, 0); put(0x1301, 0); put(0x1302, project); put(0x1303, 0);
    put(0x1306, 0); put(0x1308, 1); put(0x1309, 0);
    put(record, 5); put(record + 6U, 0); put(0xda13, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosSecondarySelection selection;
    selection.accepted = true; selection.project = project; selection.next_instruction = 0x9fc2;
    assert(!begin_millennium_dos_secondary_event(game, memory, 0, cs, selection).accepted);
    const auto start = begin_millennium_dos_secondary_event(game, memory, 1, cs, selection);
    assert(start.accepted && start.ax == 6 && start.target == 0x4d36 && start.return_instruction == 0x9fcd);
    assert(memory.read_dos_owned_byte(cs, 0xda13) == 0);
    assert(memory.apply(start.effects).accepted && memory.read_dos_owned_byte(cs, 0xda13) == 6);
    setup = {"secondary-start-detached", true, {}};
    put(record + 6U, 1);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_secondary_event(game, memory, 1, cs, selection).accepted);
}
