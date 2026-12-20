#include "engine/millennium_dos_research_secondary_draw.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, vs = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-draw-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x4e17U, 0x38U}, {0x04d8U, 0x17U},
             {0x0498U, 0x20U}, {0x0124U, 13U}, {0x49caU, 12U}, {0x4d28U, 4U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x21U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i) put(vs, start + i, video[start + i]);
    put(0, 0x244, 0); put(0, 0x245, 0); put(0, 0x246, 0); put(0, 0x247, 0x60);
    put(cs, 0xda13, 6); put(cs, 0xda05, 4); put(cs, 0x07d8, 0);
    for (const auto& [at, value] : {std::pair{0x07e2U, 64U}, {0x07e4U, 568U}, {0x07e6U, 52U}, {0x07e8U, 166U}}) {
        put(cs, at, static_cast<std::uint8_t>(value)); put(cs, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    MillenniumDosSecondaryGeometry geometry;
    geometry.accepted = true; geometry.return_instruction = 0x4d5f; geometry.resume_target = 0x4e17;
    geometry.mouse_requests = {{{8, 52, 166}, {7, 64, 568}}};
    const auto draw = draw_millennium_dos_secondary_rectangle(game, memory, vga, 1, cs, geometry, video, vs);
    assert(draw.accepted && draw.requires_vga_port_commit && draw.next_instruction == 0x9fcd);
    assert(memory.apply(draw.effects).accepted);
    for (unsigned p = 0; p < 4; ++p) {
        const auto read = [&](unsigned at) { return memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
            static_cast<std::uint16_t>(p), at}); };
        assert(read(48U * 80U + 7U) == (p < 3 ? 255 : 0));
        assert(read(175U * 80U + 72U) == (p < 3 ? 255 : 0));
        assert(!read(48U * 80U + 6U));
    }
    vga.ega_mode_graphics_controller_registers[8] = 0;
    assert(!draw_millennium_dos_secondary_rectangle(game, memory, vga, 1, cs, geometry, video, vs).accepted);
}
