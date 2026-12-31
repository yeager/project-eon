#include "millennium_dos_empty_base_slot_click_test.hpp"
#include "engine/millennium_dos_base_empty_slot_render.hpp"
#include "engine/millennium_dos_base_view_return.hpp"
#include <cassert>
#include <iostream>

inline void test_millennium_dos_base_empty_slot_render(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    test_millennium_dos_empty_base_slot_click(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, eg6 = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"base-slot-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, width, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::word, value);
    };
    for (const auto& [start, count] : {std::pair{0x8528U, 0x86U}, {0x85aeU, 0x26U},
             {0x05f1U, 0x61U}, {0x077eU, 0x3fU}, {0x073cU, 0x42U},
             {0x0b76U, 0x27U}, {0x0bd7U, 8U}, {0x0bdfU, 8U}, {0x76e9U, 7U}, {0x7c12U, 6U}})
        for (unsigned i = 0; i < count; ++i) byte(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"base-slot-register-fixture", true, {}};
    word(cs, 0x0112, 4); word(cs, 0x0116, data); word(cs, 0xda20, 0x12cc);
    word(cs, 0x75a6, 0x317f); byte(cs, 0x75a8, 9); byte(cs, 0x75a9, 0xa7);
    byte(cs, 0x05c8, 0); byte(cs, 0x07d8, 0); byte(cs, 0x07f9, 0); byte(cs, 0x07d9, 1);
    word(cs, 0x0107, 0xa000);
    for (unsigned slot = 0; slot < 8; ++slot) word(cs, 0x1356U + 4U * slot, 0);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(eg6, 0x20, 0); word(eg6, 0x22, 0); word(eg6, 0x688, 0x608); word(eg6, 0x68a, 0x608);
    for (unsigned slot = 0; slot < 8; ++slot)
      for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned col = 0; col < 20; ++col)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                    (slot < 4 ? 6U + slot : 13U + slot) * 640U + row * 80U + col}, MemoryTransferElementWidth::byte, 0);
    const auto initialized = memory.apply(setup);
    if (!initialized.accepted) std::cerr << initialized.error << '\n';
    assert(initialized.accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.next_instruction = 0x8562; prior.next_target = 0x068a; prior.ax = 0xa8;
    auto invalid = prior; ++invalid.ax;
    assert(!render_millennium_dos_base_first_empty_slot(game, bank, driver, memory, vga, eg6, invalid).sequence.accepted);
    const auto result = render_millennium_dos_base_first_empty_slot(game, bank, driver, memory, vga, eg6, prior);
    if (!result.sequence.accepted) std::cerr << result.sequence.error << '\n';
    assert(result.sequence.accepted && result.ports.size() == 8);
    assert(result.sequence.checkpoint.next_instruction == 0x85a5 && result.sequence.checkpoint.dx == 0xa9);
    assert(memory.apply(result.sequence.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0x7b);
    assert(memory.read_dos_owned_byte(cs, 0x05cb) == 0x0b);
    assert(memory.read_dos_owned_byte(eg6, 0x20) == 16);
    auto next = result.sequence.checkpoint;
    for (unsigned slot = 0; slot < 8; ++slot) {
        const auto loop = advance_millennium_dos_base_empty_slot_loop(game, memory, next);
        assert(loop.accepted); next = loop.checkpoint;
        if (slot < 7) {
            const auto rendered = render_millennium_dos_base_first_empty_slot(game, bank, driver, memory, vga, eg6, next);
            if (!rendered.sequence.accepted || rendered.ports.size() != 8)
                std::cerr << "slot " << slot + 1U << " error " << rendered.sequence.error
                    << " ports " << rendered.ports.size() << '\n';
            assert(rendered.sequence.accepted && rendered.ports.size() == 8);
            assert(memory.apply(rendered.sequence.effects).accepted); next = rendered.sequence.checkpoint;
        }
    }
    assert(next.next_instruction == 0x85ab && next.next_target == 0x0bd7);
    const auto release = prepare_millennium_dos_base_view_release(game, driver, memory, eg6, next);
    if (!release.accepted) std::cerr << release.error << '\n';
    assert(release.accepted && memory.apply(release.effects).accepted);
    assert(memory.read_dos_owned_byte(eg6, 0x20) == (3900U & 255U));
    assert(memory.read_dos_owned_byte(eg6, 0x21) == (3900U >> 8U));
    assert(memory.read_dos_owned_byte(eg6, 0x24) == 0x0c);
    const auto held = wait_millennium_dos_base_view_release(game, memory, release.checkpoint, MillenniumDosMouseState{1, 1, 1});
    assert(held.accepted && held.checkpoint.next_instruction == 0x85c9);
    const auto up = wait_millennium_dos_base_view_release(game, memory, held.checkpoint, MillenniumDosMouseState{1, 1, 0});
    assert(up.accepted && up.checkpoint.next_instruction == 0x85d1 && memory.apply(up.effects).accepted);
    auto key_memory=memory;
    setup={"base-slot-keyboard",true,{}};
    byte(cs,0x07f9,1); byte(cs,0x2f23,1); byte(cs,0x2f36,0);
    assert(key_memory.apply(setup).accepted);
    const auto key_held=wait_millennium_dos_base_view_release(game,key_memory,release.checkpoint,{});
    assert(key_held.accepted && key_held.checkpoint.next_instruction==0x85c9);
    setup={"base-slot-keyboard-up",true,{}}; byte(cs,0x2f23,0);
    assert(key_memory.apply(setup).accepted);
    const auto key_up=wait_millennium_dos_base_view_release(game,key_memory,key_held.checkpoint,{});
    assert(key_up.accepted && key_up.checkpoint.next_instruction==0x85d1);
    assert(!finish_millennium_dos_base_view_cursor(game, memory, up.checkpoint));
    // The cursor service is tested separately. Supply its owned visibility byte.
    setup = {"base-slot-cursor-fixture", true, {}}; byte(cs, 0x07d8, 1);
    assert(memory.apply(setup).accepted);
    const auto resumed = finish_millennium_dos_base_view_cursor(game, memory, up.checkpoint);
    assert(resumed && resumed->next_instruction == 0x76e9 && resumed->next_target == 0x0b76);
    setup = {"base-slot-occupied", true, {}}; word(cs, 0x1356, 1);
    assert(memory.apply(setup).accepted);
    assert(!render_millennium_dos_base_first_empty_slot(game, bank, driver, memory, vga, eg6, prior).sequence.accepted);
}
