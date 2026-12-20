#include "engine/millennium_dos_research_secondary_rectangle.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ts = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-rectangle-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9fc2U, 0x1fU}, {0x4d36U, 0x29U},
             {0x0bd7U, 8U}, {0x06cfU, 0x0cU}, {0x0131U, 0x0dU}, {0x49caU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < text.size(); ++i) put(ts, i, text[i]);
    put(cs, 0xda13, 6); put(cs, 0x07d8, 0);
    put(0, 0x24c, 0); put(0, 0x24d, 0); put(0, 0x24e, 0); put(0, 0x24f, 0x60);
    assert(memory.apply(setup).accepted);
    MillenniumDosSecondaryStart caller;
    caller.accepted = true; caller.ax = 6; caller.target = 0x4d36; caller.return_instruction = 0x9fcd;
    const auto call = begin_millennium_dos_secondary_rectangle(game, memory, 1, cs, caller, text, ts);
    assert(call.accepted && call.si == 0x49ca && call.ax == 1
        && call.target == 0x4e4f && call.return_instruction == 0x4d5f);
    assert(memory.apply(call.effects).accepted && memory.read_dos_owned_byte(cs, 0x011f) == 0);
    setup = {"secondary-rectangle-mouse-boundary", true, {}};
    put(cs, 0x07d8, 1);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_secondary_rectangle(game, memory, 1, cs, caller, text, ts).accepted);
}
