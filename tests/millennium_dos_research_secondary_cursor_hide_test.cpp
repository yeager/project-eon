#include "engine/millennium_dos_research_secondary_cursor_hide.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_cursor_hide(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-cursor-hide-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9ebcU, 0x12U}, {0x0bd7U, 8U},
             {0x0bdfU, 0x72U}, {0x09faU, 0x12U}, {0x0a0cU, 0xd7U},
             {0x04efU, 0x2aU}, {0x0caaU, 10U}, {0x0d68U, 0xc1U}, {0x9f1aU, 3U},
             {0x0b0cU, 0x2fU}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}, {0x9feeU, 3U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x07d8, 1); put(0x07d9, 1); put(0x07f9, 0); put(0xda1e, 2); put(0xda05, 4); put(0x0121, 0);
    put(0x0107, 0); put(0x0108, 0xa0); put(0x07d6, 0xea); put(0x07d7, 8);
    put(0x07da, 40); put(0x07db, 0); put(0x07dc, 10); put(0x07dd, 0);
    for (unsigned i = 0; i < 192; ++i) put(0x07faU + i, static_cast<std::uint8_t>(i));
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x12a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosSecondaryInputDispatch input;
    input.accepted = true; input.target = 0x9ebc; input.return_instruction = 0x9f1a;
    const auto hide = hide_millennium_dos_secondary_cursor(game, memory, vga, 1, cs, input);
    assert(hide.accepted && hide.requires_vga_port_commit && hide.effects.effects.size() == 193);
    assert(hide.next_instruction == 0x9ebf && hide.target == 0x0b0c);
    assert(memory.apply(hide.effects).accepted && memory.read_dos_owned_byte(cs, 0x07d8) == 0);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 1, 810}) == 48);
    const auto already = hide_millennium_dos_secondary_cursor(game, memory, vga, 1, cs, input);
    assert(already.accepted && !already.requires_vga_port_commit && already.effects.effects.empty());
    assert(begin_millennium_dos_secondary_hide(game, memory, 1, cs, input).accepted);
    setup = {"secondary-production-cursor-fixture", true, {}};
    put(0xda1e, 10); put(0xda13, 6);
    assert(memory.apply(setup).accepted);
    input.return_instruction = 0x9fee;
    assert(hide_millennium_dos_secondary_cursor(game, memory, vga, 1, cs, input).accepted);
    const auto production_call = begin_millennium_dos_secondary_hide(game, memory, 1, cs, input);
    assert(production_call.accepted && memory.apply(production_call.effects).accepted);
    MillenniumDosSecondarySoundReturn sound{1, cs, 2, 0x9ec8, true, false};
    const auto returned = finish_millennium_dos_secondary_hide(memory, production_call, &sound);
    assert(returned.accepted && returned.returned.instruction == 0x9fee);
    setup = {"secondary-keyboard-cursor-fixture", true, {}};
    put(0x07f9, 1); put(0x07d8, 1);
    assert(memory.apply(setup).accepted);
    const auto keyboard_hide = hide_millennium_dos_secondary_cursor(game, memory, vga, 1, cs, input);
    assert(keyboard_hide.accepted && keyboard_hide.requires_vga_port_commit);
    assert(memory.apply(keyboard_hide.effects).accepted);
    assert(begin_millennium_dos_secondary_hide(game, memory, 1, cs, input).accepted);
    setup = {"secondary-detached-state", true, {}};
    put(0xda1e, 10); put(0xda13, 7);
    assert(memory.apply(setup).accepted);
    assert(!hide_millennium_dos_secondary_cursor(game, memory, vga, 1, cs, input).accepted);
    assert(!begin_millennium_dos_secondary_hide(game, memory, 1, cs, input).accepted);
}
