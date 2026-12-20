#include "engine/millennium_dos_research_screen.hpp"

#include <cassert>

void test_millennium_dos_research_screen(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, buffer = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-screen-source", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0xb055U, 0x16U}, {0x4d2cU, 0x0aU},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU},
             {0xb075U, 0x33U}, {0xb88aU, 0x29U}, {0x4bf7U, 0x70U}})
        for (unsigned i = 0; i < count; ++i)
            dos(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    dos(0x0107, 0); dos(0x0108, 0xa0); dos(0x010a, 0); dos(0x010b, 0);
    dos(0x010c, 0); dos(0x010d, 0x70); dos(0xda05, 4); dos(0xda13, 5);
    dos(0xda1e, 7); dos(0x07d8, 0);
    for (unsigned p = 0; p < 4; ++p) for (unsigned i = 0; i < 0x2f80U; ++i)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x0b40U + i},
            static_cast<std::uint8_t>(p * 41U + i));
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.ax = 5; prior.next_instruction = 0xb060; prior.next_target = 0x4d2c;
    const auto saved = save_millennium_dos_research_screen(game, memory, vga, prior);
    assert(saved.operation.accepted && saved.saved.segment == buffer && saved.saved.offset == 0);
    assert(memory.apply(saved.operation.effects).accepted);
    setup = {"test-research-screen-change", true, {}};
    dos(0xda1e, 5);
    for (unsigned p = 0; p < 4; ++p)
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x0b40U}, 0);
    assert(memory.apply(setup).accepted);
    prior.next_instruction = 0xb0a5; prior.next_target = 0xb88a;
    auto invalid = saved.saved; ++invalid.generation;
    assert(!restore_millennium_dos_research_screen(game, memory, vga, prior, invalid).accepted);
    const auto restored = restore_millennium_dos_research_screen(game, memory, vga, prior, saved.saved);
    assert(restored.accepted && restored.next_instruction == 0xb891 && restored.effects.effects.size() == 0xbe00);
    assert(memory.apply(restored.effects).accepted);
    for (unsigned p = 0; p < 4; ++p)
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x0b40U})
            == static_cast<std::uint8_t>(p * 41U));
}
