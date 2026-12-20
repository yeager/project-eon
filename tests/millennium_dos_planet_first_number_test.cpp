#include "engine/millennium_dos_planet_first_number.hpp"

#include <cassert>
#include <stdexcept>

void test_millennium_dos_planet_first_number(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, eg6 = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-first-number-source", true, {}};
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
             {0x05f1U, 0x20U}, {0x073cU, 0x42U}, {0x04efU, 0x2aU},
             {0x06c3U, 12U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) dos(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) dos(data, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) dos(eg6, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"test-planet-first-number-state", true, {}};
    word(cs, 0x0116, data); dos(cs, 0xda05, 4); word(cs, 0xda20, 0x12cc);
    dos(cs, 0x12e5, 0); dos(cs, 0x12d4, 1); dos(cs, 0x12d5, 0);
    dos(cs, 0x12cc, 0); dos(cs, 0x12cd, 0); word(cs, 0x12ce, 0); dos(cs, 0x12d2, 0);
    dos(cs, 0x75a8, 1); word(cs, 0x75a6, 0x306f);
    dos(cs, 0x7c12, 0x16); word(cs, 0x7c13, 0x140c); dos(cs, 0x7c15, 0x10);
    dos(cs, 0x7c16, 4); dos(cs, 0x7c17, 0);
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    for (unsigned row = 0; row < 8; ++row)
        for (unsigned col = 0; col < 2; ++col)
            put(NativeRuntimeAddressSpace::ega_planar, 0, 0x3218U + row * 80U + col, 0xff);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = prior.map_planet_panel = true;
    prior.next_instruction = 0x8489; prior.next_target = 0x05f1;
    const auto pos = advance_millennium_dos_planet_first_number(game, bank, driver, memory, vga, eg6, prior);
    if (!pos.sequence.accepted) throw std::runtime_error("Planet first position fixture: " + pos.sequence.error);
    assert(pos.sequence.accepted && pos.sequence.checkpoint.next_instruction == 0x8497);
    assert(memory.apply(pos.sequence.effects).accepted);
    const auto digit = advance_millennium_dos_planet_first_number(game, bank, driver, memory, vga, eg6,
        pos.sequence.checkpoint);
    assert(digit.sequence.accepted && !digit.ports.empty()
        && digit.sequence.checkpoint.next_instruction == 0x84a2);
    assert(memory.apply(digit.sequence.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x06db) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 0x15);
    assert(!advance_millennium_dos_planet_first_number(game, bank, driver, memory, vga, eg6, prior).sequence.accepted);
}
