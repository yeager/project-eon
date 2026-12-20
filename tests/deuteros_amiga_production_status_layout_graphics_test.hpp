#pragma once

#include "engine/deuteros_amiga_production_status_layout_graphics_eon.hpp"
#include "deuteros_amiga_production_status_layout_return_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_layout_graphics_live(
    const eon::DeuterosAmigaProductionStatusLayoutGraphicsEon& result,
    const eon::NativeRuntimeMemoryCheckpoint& memory) {
    using namespace eon;
    assert(result.accepted && result.eon_rendered && !result.original_execution_observed
        && result.source == 0x6fe0e && result.source_end == 0x70240
        && result.copied_bytes == 1536 && result.stop_before_address == 0x24d9e);
    std::array<int, 1536> pixels;
    pixels.fill(-1);
    for (const auto& cell : memory.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear || cell.location.offset < result.destination)
            continue;
        const auto offset = cell.location.offset - result.destination;
        const auto plane = offset / 0x1f40U, remainder = offset % 0x1f40U;
        const auto row = remainder / 0x28U, column = remainder % 0x28U;
        if (plane < 4 && row < 48 && column < 8)
            pixels[(plane * 48U + row) * 8U + column] = cell.value;
    }
    std::vector<std::uint8_t> bytes;
    for (const auto pixel : pixels) {
        if (pixel < 0) throw std::runtime_error("Production layout graphics live output is unowned");
        bytes.push_back(static_cast<std::uint8_t>(pixel));
    }
    assert(to_hex(sha256(bytes)) == "91b46ddb216bf185be316382e440ba80693ca93443833b68b91ba400d10e7842");
}

// Call with the genuine-media memory immediately after the layout step.
inline void test_deuteros_amiga_production_status_layout_graphics(
    const eon::DeuterosAmigaProductionStatusLayoutEon& layout,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto before = memory.checksum();
    auto invalid = layout;
    invalid.d0 = 0;
    assert(!advance_deuteros_amiga_production_status_layout_graphics(invalid, graphics, memory).accepted);
    assert(memory.checksum() == before);
    auto damaged = memory;
    const auto byte = read(damaged, 0x6fe0e, 1);
    if (!byte) throw std::runtime_error("Production layout graphics source is unowned");
    const auto changed = damaged.apply({"test-production-layout-graphics-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x6fe0e}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}});
    if (!changed.accepted) throw std::runtime_error(changed.error);
    const auto damaged_before = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_layout_graphics(layout, graphics, damaged).accepted);
    assert(damaged.checksum() == damaged_before);
    const auto result = advance_deuteros_amiga_production_status_layout_graphics(layout, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production layout graphics fixture: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed && result.source == 0x6fe0e
        && result.source_end == 0x70240 && result.destination == graphics.display_base + 0x6e8
        && result.copied_bytes == 1536 && result.stop_before_address == 0x24d9e
        && (result.packet_families == std::array<std::uint32_t, 4>{112, 1, 1, 158}));
    std::vector<std::uint8_t> pixels;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 48; ++row) {
            const auto bytes = memory.read_linear_range(result.destination + plane * 0x1f40U + row * 0x28U, 8);
            if (!bytes) throw std::runtime_error("Production layout graphics output is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
    assert(to_hex(sha256(pixels)) == "91b46ddb216bf185be316382e440ba80693ca93443833b68b91ba400d10e7842");
    test_deuteros_amiga_production_status_layout_return(result, graphics, memory);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_layout_graphics(layout, graphics, memory).accepted);
    assert(memory.checksum() == after && live.checksum() == before);
}
