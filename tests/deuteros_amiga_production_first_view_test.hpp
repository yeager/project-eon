#pragma once

#include "engine/deuteros_amiga_production_first_view_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_first_view(
    const eon::DeuterosAmigaProductionPaletteEonResult& palette,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& live) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-production-view-live-cells", true, {}};
    const auto contains = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
        return address >= start && address - start < size;
    };
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (contains(address, 0x24c6a, 10) || contains(address, 0x41422, 14)
            || contains(address, 0x42006, 4) || contains(address, 0x41bb4, 0xbe)
            || contains(address, 0x41c72, 0xd2) || contains(address, 0x5580c, 6883)
            || contains(address, 0x12fec, 4) || contains(address, 0x1f168, 4)
            || contains(address, 0x1ed24, 16)) {
            seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, cell.value});
        }
    }
    if (!memory.apply(seed).accepted) throw std::runtime_error("Production view fixture seed failed");
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(0x5580c, 1);
    if (!byte) throw std::runtime_error("Production view stream is not owned");
    assert(damaged.apply({"test-production-view-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x5580c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*byte)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_first_view(palette, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto view = advance_deuteros_amiga_production_first_view(palette, graphics, memory);
    if (!view.accepted) throw std::runtime_error("Production view fixture: " + view.error);
    assert(view.eon_decoded && !view.original_execution_observed && view.source == 0x5580c
        && view.source_end == 0x572ef && view.output_bytes == 21504
        && view.destination == graphics.display_base + 0x286 && view.stop_before_address == 0x24c74
        && view.packet_families == (std::array<std::uint32_t, 4>{638, 479, 1, 265}));
    std::vector<std::uint8_t> pixels;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 168; ++row) {
            const auto bytes = memory.read_linear_range(view.destination + plane * 0x1f40U + row * 0x28U, 32);
            if (!bytes) throw std::runtime_error("Production view destination is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
    assert(to_hex(sha256(pixels)) == "b3085f68281f37095dc08b2f18e69644b2b7b86c803830b2bba5de47e3d487e4");
    const auto checksum = memory.checksum();
    assert(!advance_deuteros_amiga_production_first_view(palette, graphics, memory).accepted
        && memory.checksum() == checksum);
}
