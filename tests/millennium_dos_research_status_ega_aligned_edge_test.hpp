#pragma once

#include "engine/millennium_dos_research_status_ega_aligned_edge.hpp"
#include <cassert>
#include <iostream>

// Original driver with controlled owned descriptor, planar source and screen.
inline void test_millennium_dos_research_status_ega_aligned_edge(std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    const auto g = *millennium_dos_research_status_sprite_geometry(0x84);
    const auto route = *millennium_dos_research_status_ega_route(0x84, 2);
    assert(!route.unaligned && route.first_mask == 0x0f && route.second_mask == 0);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-aligned-edge-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](NativeRuntimeAddressSpace space, std::uint16_t seg, unsigned offset, W width, unsigned value) {
        setup.effects.push_back({setup.effects.size() + 1U, {space, seg, offset}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = NativeRuntimeAddressSpace::dos_segmented;
    put(dos, cs, 0x4360, W::word, 2);
    put(dos, cs, 0x435c, W::word, g.x);
    put(dos, cs, 0x4364, W::word, g.columns);
    put(dos, 0x5800, 0x0193, W::byte, 0x0f);
    for (unsigned i = 0; i < g.plane_stride() * 4U; ++i) put(dos, 0x9000, i, W::byte, 0xa5);
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 0; row < g.rows; ++row)
        for (unsigned col = 0; col < g.row_bytes(); ++col)
            put(NativeRuntimeAddressSpace::ega_planar, p, g.destination() + row * 80U + col, W::byte, 0x55);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxRecordRenderCheckpoint render;
    render.generation = 1; render.game_segment = cs; render.index = 0x84;
    render.width = g.rows; render.height = g.columns; render.plane_stride = g.plane_stride();
    render.planar_segment = 0x9000; render.research_status = true;
    MillenniumDosPostGxEgaBridgeOutcome bridge;
    bridge.generation = 1; bridge.game_segment = cs; bridge.driver_segment = 0x5800;
    bridge.driver_entry_sp = 0x0fec; bridge.scratch_entry_sp = 0x1000;
    bridge.prepared.source_segment = render.planar_segment;
    bridge.prepared.source_width = g.columns; bridge.prepared.source_height = g.rows;
    bridge.prepared.width_groups = g.row_bytes(); bridge.prepared.image_byte_count_low = g.plane_stride();
    bridge.alignment.next_instruction_address = 0x0959;
    bridge.alignment.endpoint = MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary;
    bridge.alignment.final_di = g.destination();
    bridge.alignment.reads.push_back({1, 0x091e, cs, 0x435c, static_cast<std::uint8_t>(g.x)});
    bridge.alignment.reads.push_back({2, 0x0930, cs, 0x4364, static_cast<std::uint8_t>(g.columns)});
    bridge.alignment.reads.push_back({3, 0x0944, cs, 0x4360, 2});
    bridge.alignment.first_mask_write = MillenniumDosVideoFunctionSixEgaAlignmentByteWrite{0x092d, 0x5800, 0x01c5, route.first_mask};
    bridge.alignment.second_mask_write = MillenniumDosVideoFunctionSixEgaAlignmentByteWrite{0x0941, 0x5800, 0x01c6, route.second_mask};
    bridge.register_select.port_value = 3;
    bridge.register_select.flags_push.value = 0x0246;
    bridge.lookup.final_dx = 0xa000;
    assert(bridge.alignment.reads.size() == 3 && bridge.prepared.source_segment == 0x9000);
    assert(bridge.prepared.width_groups == g.row_bytes());
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x122;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto copied = copy_millennium_dos_research_status_aligned_edge(driver, bridge, render, vga, memory);
    if (!copied.outcome) std::cerr << copied.error << '\n';
    assert(copied.outcome && copied.outcome->checkpoint.research_status);
    assert(memory.apply(copied.outcome->effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, g.destination()}) == 0x55);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, g.destination() + 1U}) == 0xa5);
    ++render.generation;
    assert(!copy_millennium_dos_research_status_aligned_edge(driver, bridge, render, vga, memory).outcome);
}
