#pragma once

#include "engine/millennium_dos_file_panel_draw.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video) {
    constexpr std::uint16_t cs = 0x4000, vs = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-draw-fixture", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x4e17U, 0x38U}, {0x04d8U, 0x17U},
             {0x0498U, 0x20U}, {0x0124U, 13U}, {0x4b1aU, 12U}, {0x4d09U, 0x17U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x29U},
             {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i) put(vs, start + i, video[start + i]);
    const auto word = [&](std::uint16_t seg, unsigned at, unsigned value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    word(0, 0x0244, 0); word(0, 0x0246, vs);
    word(cs, 0x4d28, 7); word(cs, 0x4d2a, 15);
    word(cs, 0x07e2, 16); word(cs, 0x07e4, 616);
    word(cs, 0x07e6, 38); word(cs, 0x07e8, 100);
    put(cs, 0xda05, 4); put(cs, 0x07d8, 0); put(cs, 0x07d9, 1);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.cx = 0x7415; prior.si = 0x4b1a; prior.ax = 15;
    prior.next_instruction = 0x4d5f; prior.next_target = 0x4e17;
    MillenniumDosFilePanelGeometry geometry;
    geometry.accepted = true; geometry.return_instruction = 0x4d5f; geometry.resume_target = 0x4e17;
    geometry.mouse_requests = {{{8, 38, 100}, {7, 16, 616}}};
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto draw = draw_millennium_dos_file_panel(game, memory, vga, prior, geometry, video, vs);
    assert(draw.accepted && draw.return_instruction == 0x7428 && draw.ega_graphics_controller_writes == 473);
    auto wrong = prior; ++wrong.generation;
    assert(!draw_millennium_dos_file_panel(game, memory, vga, wrong, geometry, video, vs).accepted);
    assert(memory.apply(draw.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 34U * 80U + 1U}) == 255);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 3, 109U * 80U + 78U}) == 0);
    assert(!memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 110U * 80U + 1U}));
}
} // namespace eon::test
