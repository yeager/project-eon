#pragma once

#include "engine/millennium_dos_base_occupied_slot_render.hpp"
#include <cassert>
#include <iostream>

// Original code and media, with an explicit occupied-object fixture.
inline void test_millennium_dos_base_occupied_slot_render(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, eg6 = 0x6000, pool = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"base-occupied-source", true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, width, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::word, value);
    };
    for (const auto& [start, count] : {std::pair{0x8528U, 0x86U}, {0x05f1U, 0x61U},
             {0x077eU, 0x3fU}, {0x073cU, 0x42U}, {0x5a3aU, 2U}, {0x5a44U, 0x37U},
             {0x5b04U, 0x0bU}, {0x06c3U, 0x0cU}, {0x594aU, 2U}})
        for (unsigned i = 0; i < count; ++i) byte(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"base-occupied-registers", true, {}};
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, data);
    word(cs, 0xda20, 0x12cc); word(cs, 0x75a6, 0x317f); byte(cs, 0x75a8, 9);
    word(cs, 0x1354, 4); word(cs, 0x1356, 1);
    byte(pool, 4, 1); word(pool, 4 + 0x1a, 2); byte(pool, 4 + 0x4f, 0);
    for (unsigned i = 1; i <= 8; ++i) byte(pool, 4 + i, game[0x8be6U - 0x100U + i]);
    byte(cs, 0x05c8, 0); word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(eg6, 0x20, 0); word(eg6, 0x22, 0); word(eg6, 0x688, 0x608); word(eg6, 0x68a, 0x608);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned col = 0; col < 20; ++col)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                    6U * 640U + row * 80U + col}, MemoryTransferElementWidth::byte, 0);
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
    assert(!render_millennium_dos_base_occupied_slot(game, bank, driver, memory, vga, eg6, invalid).sequence.accepted);
    const auto rendered = render_millennium_dos_base_occupied_slot(game, bank, driver, memory, vga, eg6, prior);
    if (!rendered.sequence.accepted) std::cerr << rendered.sequence.error << '\n';
    assert(rendered.sequence.accepted && rendered.ports.size() == 9);
    assert(rendered.sequence.checkpoint.next_instruction == 0x5b05
        && rendered.sequence.checkpoint.next_target == 0x44a6
        && rendered.sequence.checkpoint.ax == 0x8c && rendered.sequence.checkpoint.si == 0x594c
        && rendered.sequence.checkpoint.helper_segment == cs);
    assert(memory.apply(rendered.sequence.effects).accepted);
}
