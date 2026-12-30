#pragma once

#include "engine/millennium_dos_research_status_ega_unaligned.hpp"
#include <cassert>
#include <iostream>

// Controlled source and framebuffer values exercise the driver-copy adapter.
inline void test_millennium_dos_research_status_ega_unaligned(std::span<const std::uint8_t> driver) {
    using namespace eon;
    for (unsigned index = 0x7d; index <= 0x89; ++index) {
        const auto g = millennium_dos_research_status_sprite_geometry(index);
        assert(g);
        for (unsigned y = 0; y < 4; ++y) {
            const auto r = millennium_dos_research_status_ega_route(index, y);
            assert(r && r->unaligned == (((g->x ^ y) & 3U) != 0));
            if (r->unaligned && (g->x & 3U)) assert(r->existing_unaligned_copy_supported);
        }
    }
    assert(!millennium_dos_research_status_ega_route(0x7c, 0));
    const auto g = *millennium_dos_research_status_sprite_geometry(0x7d);
    const auto r = *millennium_dos_research_status_ega_route(0x7d, 3);
    assert(r.unaligned && r.first_mask == 0xff && r.second_mask == 0xfc);
    MillenniumDosPostGxEgaBridgeOutcome bridge;
    bridge.generation = 1; bridge.game_segment = 0x4000; bridge.driver_segment = 0x5800;
    bridge.register_select.port_value = 0x0003;
    bridge.prepared.image_byte_count_low = g.plane_stride();
    MillenniumDosEgaUnalignedEntryOutcome e;
    e.height = g.rows; e.destination_segment = 0xa000; e.destination_offset = g.destination();
    e.descriptor_segment = 0x4000; e.source_segment = 0x9000; e.source_offset = 0;
    e.source_width_groups = (g.columns + 3U) / 4U;
    e.grouped_width = e.source_width_groups; e.adjusted_ax = e.grouped_width - 1U;
    e.first_mask = r.first_mask; e.second_mask = r.second_mask; e.plane_bitmap = 1;
    e.shift_count = 2; e.y_phase = 3;
    bridge.sprite_unaligned = e;
    MillenniumDosPostGxRecordRenderCheckpoint render;
    render.generation = 1; render.game_segment = 0x4000; render.index = 0x7d;
    render.planar_segment = 0x9000; render.width = g.rows; render.height = g.columns;
    render.research_status = true;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_graphics_controller_known_mask = 0x17f;
    vga.ega_mode_graphics_controller_registers[6] = 5;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-unaligned-fixture", true, {}};
    setup.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, 0x4000, 0x4360},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 3});
    for (unsigned i = 0; i <= g.plane_stride(); ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x9000, i}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0xff});
    for (unsigned row = 0; row < e.height; ++row)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, 0, static_cast<unsigned>(e.destination_offset) + row * 80U
                + e.grouped_width - 1U}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0});
    assert(memory.apply(setup).accepted);
    const auto result = copy_millennium_dos_research_status_full_first_mask(driver, bridge, render, vga, memory);
    if (!result.outcome) std::cerr << result.error << '\n';
    assert(result.outcome && !result.outcome->checkpoint.unknown_planar_write_count);
    assert(result.outcome->effects.effects.size() == e.height * e.grouped_width);
    assert(result.outcome->effects.effects.front().value == 0xff);
    assert(result.outcome->effects.effects[e.grouped_width - 1U].value == 0xfc);
    assert(memory.apply(result.outcome->effects).accepted);
    ++render.generation;
    assert(!copy_millennium_dos_research_status_full_first_mask(driver, bridge, render, vga, memory).outcome);
}
