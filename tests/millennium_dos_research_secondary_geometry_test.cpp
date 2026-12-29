#include "engine/millennium_dos_research_secondary_geometry.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_geometry(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-geometry-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x4d53U, 0x23U}, {0x4e4fU, 0x27U},
             {0x0b1bU, 0x20U}, {0x49caU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda13, 6); put(0xda05, 4); put(0x07d8, 0); put(0x07d9, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosSecondaryRectangleCall call;
    call.accepted = true; call.si = 0x49ca; call.ax = 1;
    call.target = 0x4e4f; call.return_instruction = 0x4d5f;
    const auto geometry = finish_millennium_dos_secondary_geometry(game, memory, 1, cs, call);
    assert(geometry.accepted && geometry.return_instruction == 0x4d5f && geometry.resume_target == 0x4e17);
    assert(geometry.mouse_requests[0].function == 8 && geometry.mouse_requests[0].minimum == 52
        && geometry.mouse_requests[0].maximum == 166 && geometry.mouse_requests[1].function == 7
        && geometry.mouse_requests[1].minimum == 64 && geometry.mouse_requests[1].maximum == 568);
    assert(memory.apply(geometry.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07e6) == 52 && memory.read_dos_owned_byte(cs, 0x07e2) == 64);
    setup = {"secondary-geometry-mcga", true, {}};
    put(0xda05, 1);
    assert(memory.apply(setup).accepted);
    assert(finish_millennium_dos_secondary_geometry(game, memory, 1, cs, call).accepted);
    setup = {"secondary-geometry-detached", true, {}};
    put(0xda05, 3);
    assert(memory.apply(setup).accepted);
    assert(!finish_millennium_dos_secondary_geometry(game, memory, 1, cs, call).accepted);
}
