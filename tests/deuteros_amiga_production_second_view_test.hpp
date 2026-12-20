#pragma once

#include "engine/deuteros_amiga_production_second_view_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_second_view(
    const eon::DeuterosAmigaProductionFirstViewEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& live) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-production-second-view-live-cells", true, {}};
    const auto contains = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
        return address >= start && address - start < size;
    };
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (contains(address, 0x24c74, 10) || contains(address, 0x41430, 14)
            || contains(address, 0x41ffe, 4) || contains(address, 0x41bb4, 0xbe)
            || contains(address, 0x41c72, 0xd2) || contains(address, 0x52f08, 2377)
            || contains(address, 0x12fec, 4) || contains(address, 0x1f168, 4)
            || contains(address, graphics.display_base, 0x7d00)) {
            seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, cell.value});
        }
    }
    if (!memory.apply(seed).accepted) throw std::runtime_error("Production second view fixture seed failed");
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(0x52f08, 1);
    if (!byte) throw std::runtime_error("Production second view stream is not owned");
    assert(damaged.apply({"test-production-second-view-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x52f08},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*byte)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_second_view(previous, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto view = advance_deuteros_amiga_production_second_view(previous, graphics, memory);
    if (!view.accepted) throw std::runtime_error("Production second view fixture: " + view.error);
    assert(view.eon_decoded && !view.original_execution_observed && view.source == 0x52f08
        && view.source_end == 0x53851 && view.output_bytes == 3192
        && view.destination == graphics.display_base + 0x2a2 && view.stop_before_address == 0x24c7e
        && view.packet_families == (std::array<std::uint32_t, 4>{27, 13, 1, 0}));
    std::vector<std::uint8_t> pixels;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 133; ++row) {
            const auto bytes = memory.read_linear_range(view.destination + plane * 0x1f40U + row * 0x28U, 6);
            if (!bytes) throw std::runtime_error("Production second view destination is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
    assert(to_hex(sha256(pixels)) == "c39975578edb6c516b3ee476de9da05debcb6b05f128a0c47912422d49f498a0");
    const auto checksum = memory.checksum();
    assert(!advance_deuteros_amiga_production_second_view(previous, graphics, memory).accepted
        && memory.checksum() == checksum);
}
