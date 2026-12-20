#include "engine/millennium_dos_research_object_map_draw.hpp"
#include "engine/millennium_dos_research_object_map_select.hpp"

#include <cassert>

void test_millennium_dos_research_object_map_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, objects = 0x5000, video = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-map-draw-source", true, {}};
    const auto put = [&](NativeRuntimeLocation at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, at,
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, std::uint16_t at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    for (const auto& [start, count] : {std::pair{0xaf50U, 0x24U}, {0x5cb5U, 0x68U}, {0x76d7U, 0x19U},
             {0x0bd7U, 8U}, {0xae3aU, 6U}, {0x4e76U, 0x26U},
             {0x4d8U, 0x17U}, {0x498U, 0x20U}, {0x124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            dos(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (std::size_t i = 0; i < driver.size(); ++i)
        dos(video, static_cast<std::uint16_t>(i), driver[i]);
    dos(0, 0x244, 0); dos(0, 0x245, 0); dos(0, 0x246, 0); dos(0, 0x247, 0x60);
    dos(cs, 0x07d8, 0); dos(cs, 0xda05, 4); dos(cs, 0xda13, 0);
    for (unsigned i = 0; i < 4; ++i) dos(cs, static_cast<std::uint16_t>(0x31c7U + i), game[0x30c7U + i]);
    dos(cs, 0x31cb, 0x42); dos(cs, 0x31cc, 0); dos(cs, 0x31cd, 0x50); dos(cs, 0x31ce, 0xaf);
    dos(cs, 0x75ac, 0xc7); dos(cs, 0x75ad, 0x31); dos(cs, 0x75ae, 1);
    dos(cs, 0x75a9, 0x42); dos(cs, 0x75aa, 0x50); dos(cs, 0x75ab, 0xaf);
    dos(cs, 0x0114, 0); dos(cs, 0x0115, 0x50); dos(cs, 0x8ce9, 0); dos(cs, 0x8cea, 0x10);
    dos(objects, 0x1000, 1);
    for (unsigned plane = 0; plane < 4; ++plane) {
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 1320}, 0x55);
        put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 1319}, 0x55);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0x76e8; prior.next_target = prior.cx = 0xaf50;
    const auto selected = advance_millennium_dos_research_object_map_select(game, prior, memory);
    assert(selected.accepted && selected.checkpoint.map_navigation && memory.apply(selected.effects).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    const auto clear = draw_millennium_dos_research_object_map_clear(game, selected.checkpoint, memory, driver, video, vga);
    assert(clear.accepted && clear.checkpoint.next_instruction == 0xaf71 && clear.checkpoint.next_target == 0xae3a);
    assert(memory.apply(clear.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane) {
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 1320}) == 0);
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 1319}) == 0x55);
    }
    const auto icon = advance_millennium_dos_research_object_map_icon(game, clear.checkpoint, memory);
    assert(icon.accepted && icon.checkpoint.next_instruction == 0xae40
        && icon.checkpoint.next_target == 0x5b1f && icon.checkpoint.ax == 0x71);
    vga.current_mode = 0x13;
    assert(!draw_millennium_dos_research_object_map_clear(game, selected.checkpoint, memory, driver, video, vga).accepted);
}
