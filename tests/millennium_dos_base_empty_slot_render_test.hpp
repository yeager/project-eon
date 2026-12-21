#pragma once

#include "engine/millennium_dos_base_empty_slot_render.hpp"
#include <cassert>
#include <iostream>

inline void test_millennium_dos_base_empty_slot_render(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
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
    for (const auto& [start, count] : {std::pair{0x8528U, 0x86U}, {0x05f1U, 0x20U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) byte(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"base-slot-register-fixture", true, {}};
    word(cs, 0x0112, 4); word(cs, 0x0116, data); word(cs, 0xda20, 0x12cc);
    word(cs, 0x75a6, 0x317f); byte(cs, 0x75a8, 9); word(cs, 0x1356, 0); byte(cs, 0x05c8, 0);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(eg6, 0x20, 0); word(eg6, 0x22, 0); word(eg6, 0x688, 0x608); word(eg6, 0x68a, 0x608);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned col = 0; col < 20; ++col)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                    3840U + row * 80U + col}, MemoryTransferElementWidth::byte, 0);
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
    setup = {"base-slot-occupied", true, {}}; word(cs, 0x1356, 1);
    assert(memory.apply(setup).accepted);
    assert(!render_millennium_dos_base_first_empty_slot(game, bank, driver, memory, vga, eg6, prior).sequence.accepted);
}
