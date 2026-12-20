#include "engine/millennium_dos_f5_bulletin_initialization.hpp"
#include "engine/millennium_dos_f5_bulletin_screen_save.hpp"

#include <cassert>

void test_millennium_dos_f5_bulletin_initialization(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f5-cold-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xbe28U, 0x10U}, {0xbeafU, 0x7bU},
             {0xd0c9U, 0x3bU}, {0xbce0U, 0x14U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    // Controlled owned selector, with the original executable bytes.
    put(0xda42, 3);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1;
    sequence.game_segment = segment;
    sequence.map_navigation = sequence.map_function_five = true;
    sequence.next_instruction = 0xbe2b;
    sequence.next_target = 0xbeaf;
    const auto begin = begin_millennium_dos_f5_bulletin_initialization(game, sequence, memory);
    assert(begin.accepted && begin.saved_selector == 3 && begin.checkpoint.ax == 0x0e
        && begin.checkpoint.next_instruction == 0xbec4 && begin.checkpoint.next_target == 0xd0c9);
    assert(memory.apply(begin.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0xda42) == 0x83);
    assert(!begin_millennium_dos_f5_bulletin_initialization(game, sequence, memory).accepted);
    const auto resume = resume_millennium_dos_f5_bulletin_initialization(
        game, begin.checkpoint, memory, begin.saved_selector, 0xd0c9, 0xbec7);
    assert(resume.accepted && resume.checkpoint.ax == 0x14
        && resume.checkpoint.next_instruction == 0xbeca && resume.checkpoint.next_target == 0x4d2c);
    assert(!resume_millennium_dos_f5_bulletin_initialization(
        game, begin.checkpoint, memory, begin.saved_selector, 0x4d2c, 0xbec7).accepted);
    setup = {"test-f5-cold-detached", true, {}};
    put(0xbeaf, static_cast<std::uint8_t>(game[0xbdafU] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!resume_millennium_dos_f5_bulletin_initialization(
        game, begin.checkpoint, memory, begin.saved_selector, 0xd0c9, 0xbec7).accepted);
}

void test_millennium_dos_f5_bulletin_screen_save(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000, buffer = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f5-inner-screen", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, segment, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0xbec7U, 6U}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU},
             {0xbf19U, 0x12U}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i)
            dos(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    dos(0x0107, 0); dos(0x0108, 0xa0);
    dos(0x010a, 0); dos(0x010b, 0); dos(0x010c, 0); dos(0x010d, 0x70);
    dos(0xda05, 4); dos(0xda42, 0x80); dos(0x07d8, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 0x2f80U; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
                static_cast<std::uint8_t>(plane * 41U + i));
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_graphics_controller_known_mask = 1U << 5U;
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = segment;
    sequence.map_navigation = sequence.map_function_five = true;
    sequence.next_instruction = 0xbeca; sequence.next_target = 0x4d2c; sequence.ax = 0x14;
    const auto saved = save_millennium_dos_f5_inner_ega_screen(game, memory, vga, sequence);
    assert(saved.accepted && saved.effects.effects.size() == 0xbe00U);
    assert(memory.apply(saved.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (const unsigned i : {0U, 1U, 0x2f7fU})
            assert(memory.read_dos_owned_byte(buffer, static_cast<std::uint16_t>(plane * 0x2f80U + i))
                == static_cast<std::uint8_t>(plane * 41U + i));
    sequence.ax = 0x15;
    assert(!save_millennium_dos_f5_inner_ega_screen(game, memory, vga, sequence).accepted);
    sequence.ax = 0x14; vga.ega_mode_graphics_controller_registers[5] = 8;
    assert(!save_millennium_dos_f5_inner_ega_screen(game, memory, vga, sequence).accepted);
    setup = {"test-f5-inner-screen-change", true, {}};
    for (unsigned plane = 0; plane < 4; ++plane)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b41}, 0xff);
    assert(memory.apply(setup).accepted);
    vga.ega_mode_graphics_controller_registers[5] = 0;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    sequence.next_instruction = 0xbf2a; sequence.next_target = 0x4bf7;
    const auto restored = restore_millennium_dos_f5_inner_ega_screen(game, memory, vga, {buffer, 0}, sequence);
    assert(restored.accepted && restored.effects.effects.size() == 0xbe00U);
    assert(memory.apply(restored.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane)
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b41})
            == static_cast<std::uint8_t>(plane * 41U + 1U));
    assert(!restore_millennium_dos_f5_inner_ega_screen(game, memory, vga, {buffer, 1}, sequence).accepted);
}
