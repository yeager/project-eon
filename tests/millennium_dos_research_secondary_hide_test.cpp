#include "engine/millennium_dos_research_secondary_services.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_hide(std::span<const std::uint8_t> game) {
    using namespace eon;
    assert(millennium_dos_secondary_hide_sound_calls(0x0106, 4) == 2);
    assert(millennium_dos_secondary_hide_sound_calls(0x0106, 2) == 1);
    assert(millennium_dos_secondary_hide_sound_calls(0, 4) == 1);
    assert(millennium_dos_secondary_hide_sound_calls(0x0006, 4) == 1);
    assert(!millennium_dos_secondary_hide_sound_calls(0x0104, 4));
    std::string rejection;
    assert(!service_millennium_dos_secondary_hide_sound({}, {}, {}, {}, 0, {}, 0, {}, &rejection));
    assert(rejection == "Secondary sound caller, VGA state or media is detached");
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-hide-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9ebcU, 0x12U}, {0x0bd7U, 8U},
             {0x0b0cU, 0x2fU}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}, {0x9f1aU, 3U}, {0x9feeU, 3U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07d8, 0); put(0x07d9, 1); put(0x07f9, 0); put(0xda1e, 2); put(0x0121, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosSecondaryInputDispatch input;
    input.accepted = true; input.target = 0x9ebc; input.return_instruction = 0x9f1a;
    const auto call = begin_millennium_dos_secondary_hide(game, memory, 1, cs, input);
    assert(call.accepted && call.target == 0xd104 && call.ax == 2 && call.return_instruction == 0x9ec8);
    assert(call.mouse_requests[0].function == 8 && call.mouse_requests[1].function == 7);
    assert(memory.apply(call.effects).accepted);
    assert(!finish_millennium_dos_secondary_hide(memory, call).accepted);
    MillenniumDosSecondarySoundReturn sound{1, cs, 2, 0x9ec8, true, false};
    const auto done = finish_millennium_dos_secondary_hide(memory, call, &sound);
    assert(done.accepted && done.returned.instruction == 0x9f1a && memory.apply(done.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 0);
    setup = {"secondary-hide-disabled-sound", true, {}};
    put(0xda1e, 2); put(0x0121, 1);
    assert(memory.apply(setup).accepted);
    assert(finish_millennium_dos_secondary_hide(memory, call).accepted);
}
