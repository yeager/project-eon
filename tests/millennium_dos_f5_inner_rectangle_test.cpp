#include "engine/millennium_dos_f5_inner_rectangle.hpp"

#include <cassert>

void test_millennium_dos_f5_inner_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ts = 0x6000, vs = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f5-inner-rectangle", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xbec7U, 6U}, {0x4a72U, 12U}, {0x4d2cU, 0x40U},
             {0x4e17U, 0x38U}, {0x4e4fU, 0x27U}, {0x06cfU, 0x0cU}, {0x0131U, 13U},
             {0x0b1bU, 0x10U}, {0x0b2bU, 0x10U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(cs, 0x4d28, 7); put(cs, 0x4d29, 0); put(cs, 0x4d2a, 15); put(cs, 0x4d2b, 0);
    put(cs, 0xda05, 4); put(cs, 0x07d8, 0); put(cs, 0x07d9, 1);
    put(cs, 0x0107, 0); put(cs, 0x0108, 0xa0);
    for (unsigned i = 0; i < text.size(); ++i) put(ts, i, text[i]);
    for (unsigned i = 0; i < video.size(); ++i) put(vs, i, video[i]);
    put(0, 0x024c, 0); put(0, 0x024d, 0); put(0, 0x024e, 0); put(0, 0x024f, 0x60);
    put(0, 0x0244, 0); put(0, 0x0245, 0); put(0, 0x0246, 0); put(0, 0x0247, 0x70);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation = 1; seq.game_segment = cs; seq.map_navigation = seq.map_function_five = true;
    seq.next_instruction = 0xbeca; seq.next_target = 0x4d2c; seq.ax = 0x14;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosF4EgaScreenSave save;
    save.accepted = true; save.next_instruction = 0x4d33;
    const auto rectangle = draw_millennium_dos_f5_inner_rectangle(game, memory, vga, seq, text, ts, video, vs, save);
    assert(rectangle.accepted && rectangle.next_instruction == 0x4d6a);
    assert(memory.apply(rectangle.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x011f) == 15);
    assert(memory.read_dos_owned_byte(cs, 0x4d24) == 114);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 149U * 80U + 78U}) == 255);
    assert(!memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 150U * 80U + 78U}));
    seq.ax = 0x15;
    assert(!draw_millennium_dos_f5_inner_rectangle(game, memory, vga, seq, text, ts, video, vs, save).accepted);
}
