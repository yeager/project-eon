#include "engine/millennium_dos_planet_info_render.hpp"

#include <cassert>

void test_millennium_dos_planet_info(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x8000, eg6 = 0x6000;
    const auto dos = NativeRuntimeAddressSpace::dos_segmented;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-info-source", true, {}};
    const auto put = [&](NativeRuntimeAddressSpace space, std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, {space, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x843cU, 0xc7U}, {0x068aU, 0x1cU},
             {0x05f1U, 0x20U}, {0x073cU, 0x42U}, {0x04efU, 0x2aU}, {0x077eU, 0x3fU},
             {0x06c3U, 0x18U}, {0x7c12U, 6U}, {0x5b82U, 0x13U}})
        for (unsigned i = 0; i < count; ++i) put(dos, cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(dos, eg6, i, driver[i]);
    for (unsigned i = 0; i < 2; ++i) put(dos, data, 0x1a0U + i, bank[0x1a0U + i]);
    for (unsigned i = 0x0d4e; i <= 0x0d98; ++i) put(dos, data, i, bank[i]);
    put(dos, cs, 0x0116, 0); put(dos, cs, 0x0117, 0x80);
    put(dos, cs, 0xda05, 4); put(dos, cs, 0xda20, 0xcc); put(dos, cs, 0xda21, 0x12);
    put(dos, cs, 0x12e5, 0); put(dos, cs, 0x12d4, 1);
    put(dos, cs, 0x75a8, 1); put(dos, cs, 0x75a6, 0x6f); put(dos, cs, 0x75a7, 0x30);
    put(dos, cs, 0x05c8, 1);
    put(dos, 0, 0x024c, 0); put(dos, 0, 0x024d, 0);
    put(dos, 0, 0x024e, 0); put(dos, 0, 0x024f, 0x60);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned line = 0; line < 5; ++line)
      for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 22; ++x)
            put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                (160U + line * 8U + y) * 80U + x, 0);
    assert(memory.apply(setup).accepted);
    setup = {"test-planet-info-colour", true, {}};
    put(dos, eg6, 0x0688, 0x78); put(dos, eg6, 0x0689, 0x06);
    put(dos, eg6, 0x068a, 0x08); put(dos, eg6, 0x068b, 0x06);
    put(dos, eg6, 0x0022, 0); put(dos, eg6, 0x0023, 0);
    assert(memory.apply(setup).accepted);
    const auto plan = plan_millennium_dos_planet_info_text(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd0);
    assert(plan.accepted && plan.labels[0].offset == 0x0d55 && plan.labels[4].position == 0x1800);
    assert(!plan_millennium_dos_planet_info_text(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd1).accepted);
    assert(!position_millennium_dos_planet_info(game, driver, memory, cs, eg6, 0x1401).accepted);
    const auto position = position_millennium_dos_planet_info(game, driver, memory, cs, eg6, 0x1400);
    assert(position.accepted && memory.apply(position.effects).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto first = draw_millennium_dos_planet_info_glyph(game, bank, driver, memory, vga, cs, data, eg6, 0, 0);
    assert(first.accepted && first.background_pixels.size() == 176U * 8U && memory.apply(first.effects).accepted);
    const auto second = draw_millennium_dos_planet_info_glyph(game, bank, driver, memory, vga, cs, data, eg6, 0, 1);
    assert(second.accepted && second.background_pixels.empty() && memory.apply(second.effects).accepted);
    assert(!draw_millennium_dos_planet_info_glyph(game, bank, driver, memory, vga, cs, data, eg6, 0, 1).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = sequence.map_planet_panel = true;
    sequence.next_instruction = 0x8477; sequence.next_target = 0x068a; sequence.ax = 0xd0;
    for (unsigned step = 0; step < 70 && sequence.planet_text_phase != 5; ++step) {
        const auto result = advance_millennium_dos_planet_text(game, bank, driver, memory, vga, eg6, sequence);
        assert(result.sequence.accepted && memory.apply(result.sequence.effects).accepted);
        sequence = result.sequence.checkpoint;
    }
    assert(sequence.planet_text_phase == 5 && sequence.next_instruction == 0x847a);
    for (unsigned i = 0; i < 5; ++i)
        assert(sequence.planet_drawn[i] == 11 && sequence.planet_background[i].size() == 176U * 8U);
    const auto finish = finish_millennium_dos_planet_text(game, sequence, memory);
    assert(finish.accepted && finish.checkpoint.next_instruction == 0x8489
        && finish.checkpoint.next_target == 0x05f1 && memory.apply(finish.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7c13) == 0x0c
        && memory.read_dos_owned_byte(cs, 0x7c14) == 0x14
        && memory.read_dos_owned_byte(cs, 0x7c16) == 4);
    assert(!advance_millennium_dos_planet_text(game, bank, driver, memory, vga, eg6, finish.checkpoint).sequence.accepted);
    setup = {"test-planet-info-detached", true, {}};
    put(dos, data, 0x0d55, 0);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_planet_info_text(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd0).accepted);
}
