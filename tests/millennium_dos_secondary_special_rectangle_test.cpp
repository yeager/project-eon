#include "engine/millennium_dos_secondary_special_rectangle.hpp"

#include <cassert>
#include <cstdio>

void test_millennium_dos_secondary_special_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ts = 0x6000, vs = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"special-rectangle-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x830fU, 0x0dU}, {0x4a2aU, 12U}, {0x4d28U, 0x44U},
             {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < text.size(); ++i) put(ts, i, text[i]);
    for (unsigned i = 0; i < video.size(); ++i) put(vs, i, video[i]);
    for (const auto& [seg, at, value] : {std::tuple{0U, 0x024cU, 0U}, {0U, 0x024dU, 0U},
             {0U, 0x024eU, 0U}, {0U, 0x024fU, 0x60U}, {0U, 0x0244U, 0U},
             {0U, 0x0245U, 0U}, {0U, 0x0246U, 0U}, {0U, 0x0247U, 0x80U},
             {cs, 0xda05U, 4U}, {cs, 0x07d8U, 0U}})
        put(static_cast<std::uint16_t>(seg), at, static_cast<std::uint8_t>(value));
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = true; sequence.secondary_special_active = true;
    sequence.next_instruction = 0x4d33; sequence.ax = 0x0e;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto draw = draw_millennium_dos_secondary_special_rectangle(game, memory, vga, sequence, text, ts, video, vs);
    if (!draw.accepted) std::fprintf(stderr, "%s\n", draw.error.c_str());
    assert(draw.accepted && draw.next_instruction == 0x8318 && memory.apply(draw.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 90U * 80U + 19U}) == 255);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 3, 90U * 80U + 19U}) == 0);
    assert(!memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 89U * 80U + 19U}));
    sequence.secondary_special_active = false;
    assert(!draw_millennium_dos_secondary_special_rectangle(game, memory, vga, sequence, text, ts, video, vs).accepted);
}
