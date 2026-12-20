#include "engine/millennium_dos_planet_decimal.hpp"

#include <cassert>

void test_millennium_dos_planet_decimal(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, eg6 = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-decimal-source", true, {}};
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
             {0x05f1U, 0x20U}, {0x073cU, 0x42U}, {0x04efU, 0x2aU}, {0x06c3U, 12U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) dos(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) dos(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) dos(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"test-planet-decimal-state", true, {}};
    word(cs, 0x0116, data); dos(cs, 0xda05, 4); word(cs, 0xda20, 0x12cc);
    dos(cs, 0x12e5, 0); dos(cs, 0x12cc, 3); dos(cs, 0x12cd, 0); word(cs, 0x12ce, 11);
    dos(cs, 0x12d4, 1); dos(cs, 0x12d5, 1); dos(cs, 0x12d2, 0);
    dos(cs, 0x75a8, 1); word(cs, 0x75a6, 0x306f);
    dos(cs, 0x7c12, 0x16); word(cs, 0x7c13, 0x160c); dos(cs, 0x7c15, 0x10);
    dos(cs, 0x7c16, 4); dos(cs, 0x7c17, 0); dos(cs, 0x06db, 0); dos(cs, 0x05c8, 1);
    word(cs, 0x05ca, 0x081e); word(cs, 0x05cc, data);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(eg6, 0x20, 0x3724); word(eg6, 0x22, 0);
    word(eg6, 0x688, 0x0628); word(eg6, 0x68a, 0x0608);
    for (const unsigned origin : {0x3998U, 0x3c18U})
        for (unsigned y = 0; y < 8; ++y) for (unsigned x = 0; x < 10; ++x)
            put(NativeRuntimeAddressSpace::ega_planar, 0, origin + y * 80U + x, 0xff);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_planet_panel = true;
    prior.planet_indexed_drawn = {4, 6};
    prior.next_instruction = 0x84c4; prior.ax = 0x70; prior.planet_life_index = 0x70;
    prior.helper_segment = data; prior.helper_offset = 0x081e;
    for (unsigned field = 0; field < 2; ++field) {
        auto step = advance_millennium_dos_planet_decimal(game, bank, driver, memory, vga, eg6, prior);
        assert(step.sequence.accepted && step.sequence.checkpoint.next_target == 0x06e2);
        assert(memory.apply(step.sequence.effects).accepted);
        prior = step.sequence.checkpoint;
        for (unsigned digit = 0; digit < 5; ++digit) {
            step = advance_millennium_dos_planet_decimal(game, bank, driver, memory, vga, eg6, prior);
            assert(step.sequence.accepted && !step.ports.empty());
            assert(memory.apply(step.sequence.effects).accepted);
            prior = step.sequence.checkpoint;
        }
        assert(prior.next_instruction == (field ? 0x84e9 : 0x84d9) && !prior.next_target);
        assert(memory.read_dos_owned_byte(cs, 0x06db) == 0);
    }
}
