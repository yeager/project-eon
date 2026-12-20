#include "engine/millennium_dos_f4_ega_screen_save.hpp"
#include "engine/millennium_dos_f4_ega_screen_restore.hpp"

#include <cassert>

void test_millennium_dos_f4_ega_screen_save(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t segment = 0x4000, buffer = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f4-ega-save-source", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, segment, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0xba5eU, 6U}, {0x9d1cU, 6U}, {0x4d2cU, 10U},
             {0xbab4U, 0x18U}, {0x9ebcU, 0x12U}, {0x4bf7U, 0x70U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            dos(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    dos(0x0107, 0); dos(0x0108, 0xa0);
    dos(0x010a, 0); dos(0x010b, 0); dos(0x010c, 0); dos(0x010d, 0x70);
    dos(0xda05, 4); dos(0x07d8, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.current_mode = 0x0e;
    vga.function_zero_complete = true;
    vga.ega_mode_graphics_controller_known_mask = 1U << 5U;
    assert(!save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0xba61, 0x4d2c, 5).accepted);
    setup = {"test-f4-ega-save-planes", true, {}};
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 0x2f80U; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i},
                static_cast<std::uint8_t>(plane * 41U + i));
    assert(memory.apply(setup).accepted);
    assert(!save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0xba60, 0x4d2c, 5).accepted);
    const auto saved = save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0xba61, 0x4d2c, 5);
    assert(saved.accepted && saved.next_instruction == 0x4d33 && saved.effects.effects.size() == 0xbe00);
    const auto completed = save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0x9d22, 0x4d2c, 0x11);
    assert(completed.accepted && completed.next_instruction == 0x4d33 && completed.effects.effects.size() == 0xbe00);
    assert(!save_millennium_dos_f4_ega_screen(game, memory, vga, segment, 0x9d22, 0x4d2c, 0x13).accepted);
    assert(memory.apply(saved.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (const unsigned i : {0U, 1U, 0x2f7fU})
            assert(memory.read_dos_owned_byte(buffer, static_cast<std::uint16_t>(plane * 0x2f80U + i))
                == static_cast<std::uint8_t>(plane * 41U + i));
    setup = {"test-f4-restore-change", true, {}};
    dos(0xda13, 7); dos(0xda1e, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (const unsigned i : {0U, 1U, 0x2f7fU})
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + i}, 0);
    assert(memory.apply(setup).accepted);
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask |= (1U << 1U) | (1U << 3U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    assert(!restore_millennium_dos_f4_ega_screen(game, memory, vga, {buffer, 0}, segment, 0xbab9, 0x4bf7).accepted);
    const auto restored = restore_millennium_dos_f4_ega_screen(game, memory, vga, {buffer, 0}, segment, 0xbaba, 0x4bf7);
    assert(restored.accepted && restored.effects.effects.size() == 0xbe00U && memory.apply(restored.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (const unsigned i : {0U, 1U, 0x2f7fU})
            assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                0x0b40U + i}) == static_cast<std::uint8_t>(plane * 41U + i));
}
