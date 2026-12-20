#pragma once

#include "engine/millennium_dos_file_panel_init_rectangle.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_init_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video) {
    constexpr std::uint16_t cs = 0x4000, vs = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-init-rectangle-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xc980U, 0x18U}, {0x4d36U, 0x35U},
             {0x4e17U, 0x38U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U},
             {0x0bd7U, 8U}, {0x4b26U, 12U}, {0x4b56U, 12U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x29U},
             {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i) put(vs, start + i, video[start + i]);
    put(0, 0x0244, 0); put(0, 0x0245, 0); put(0, 0x0246, 0); put(0, 0x0247, 0x60);
    put(cs, 0x07d8, 0); put(cs, 0xda05, 4); put(cs, 0x011f, 7);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true; prior.cx = 0x7415;
    prior.next_instruction = 0xc989; prior.next_target = 0x4d36; prior.ax = 0x23;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x13a; vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto first = draw_millennium_dos_file_panel_init_rectangle(game, memory, vga, prior, video, vs);
    assert(first.accepted && first.return_instruction == 0xc98c && first.ega_graphics_controller_writes == 305);
    assert(memory.apply(first.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 52U * 80U + 5U}) == 255);
    prior.next_instruction = 0xc98f; prior.ax = 0x27;
    const auto second = draw_millennium_dos_file_panel_init_rectangle(game, memory, vga, prior, video, vs);
    assert(second.accepted && second.return_instruction == 0xc992 && memory.apply(second.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 3, 99U * 80U + 74U}) == 0);
    prior.ax = 0x23;
    assert(!draw_millennium_dos_file_panel_init_rectangle(game, memory, vga, prior, video, vs).accepted);
}
} // namespace eon::test
