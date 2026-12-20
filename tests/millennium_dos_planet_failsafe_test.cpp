#include "engine/millennium_dos_planet_failsafe.hpp"

#include <cassert>

void test_millennium_dos_planet_failsafe(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, eg6 = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-failsafe-source", true, {}};
    const auto put = [&](NativeRuntimeAddressSpace space, std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, {space, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put(NativeRuntimeAddressSpace::dos_segmented, seg, at, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        dos(seg, at, static_cast<std::uint8_t>(value));
        dos(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x843cU, 0xc7U}, {0x068aU, 0x1cU},
             {0x05f1U, 0x20U}, {0x06c3U, 12U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) dos(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) dos(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) dos(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"test-planet-failsafe-state", true, {}};
    word(cs, 0x0116, data); dos(cs, 0xda05, 4); word(cs, 0xda20, 0x12cc);
    dos(cs, 0x12e5, 0); dos(cs, 0x12d4, 1); dos(cs, 0x12d5, 1);
    dos(cs, 0x12cc, 0); dos(cs, 0x12cd, 0); word(cs, 0x12ce, 17); dos(cs, 0x12d2, 0);
    dos(cs, 0x75a8, 1); word(cs, 0x75a6, 0x306f);
    dos(cs, 0x7c12, 0x16); dos(cs, 0x7c15, 0x10); dos(cs, 0x7c17, 0);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(eg6, 0x20, 0x3498); word(eg6, 0x22, 0);
    word(eg6, 0x688, 0x0628); word(eg6, 0x68a, 0x0608);
    for (const unsigned origin : {0x16bcU, 0x193cU})
        for (unsigned p = 0; p < 4; ++p) for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 18; ++x)
            put(NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), origin + y * 80U + x, 0xff);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_planet_panel = true;
    prior.next_instruction = 0x84ab; prior.next_target = 0x068a; prior.ax = 0xf1;
    bool returned = false;
    for (unsigned i = 0; i < 24 && !returned; ++i) {
        const auto step = advance_millennium_dos_planet_failsafe(game, bank, driver, memory, vga, eg6, prior);
        assert(step.sequence.accepted);
        assert(memory.apply(step.sequence.effects).accepted);
        prior = step.sequence.checkpoint;
        returned = prior.next_instruction == 0x84ae;
    }
    assert(returned && prior.planet_indexed_drawn[0] == 18 && !prior.planet_indexed_drawn[1]);
    assert(prior.planet_indexed_background[0].size() == 1152
        && prior.planet_indexed_second_background.size() == 1152);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0x8b);
}
