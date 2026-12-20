#pragma once

#include "engine/deuteros_amiga_production_third_view_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_third_view(
    const eon::DeuterosAmigaProductionSecondViewEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& live) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-production-third-view-live-cells", true, {}};
    const auto contains = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
        return address >= start && address - start < size;
    };
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (contains(address, 0x24c7e, 0x24) || contains(address, 0x19d1e, 4)
            || contains(address, 0x19dc6, 2) || contains(address, 0x12fec, 4)
            || contains(address, 0x1f168, 4) || contains(address, 0x41628, 14)
            || contains(address, 0x4215e, 4) || contains(address, 0x415fe, 14)
            || contains(address, 0x42252, 4) || contains(address, 0x41bb4, 0xbe)
            || contains(address, 0x41c72, 0x1d0) || contains(address, 0x41ad2, 0x52)
            || contains(address, 0x4207e, 4) || contains(address, 0x6360a, 15U * 0x40U + 12U)
            || contains(address, 0x6ef4a, 1224) || contains(address, 0x740ae, 939)) {
            seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, cell.value});
        }
    }
    if (!memory.apply(seed).accepted) throw std::runtime_error("Production third view fixture seed failed");
    const auto pointer = memory.read_linear_range(0x19dc6, 2);
    if (!pointer) throw std::runtime_error("Production third view pointer word is not owned");
    const bool high = ((*pointer)[0] & 0x80U) != 0;
    const auto source_address = high ? 0x6ef4aU : 0x740aeU;
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(source_address, 1);
    if (!byte) throw std::runtime_error("Production third view stream is not owned");
    assert(damaged.apply({"test-production-third-view-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, source_address},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*byte)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_third_view(previous, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto view = advance_deuteros_amiga_production_third_view(previous, graphics, memory);
    if (!view.accepted) throw std::runtime_error("Production third view fixture: " + view.error);
    assert(view.eon_decoded && !view.original_execution_observed && view.high_branch == high
        && view.glyph_rendered == !high && view.source == source_address
        && view.destination == graphics.display_base + 0x1800U && view.output_bytes == 1856
        && view.stop_before_address == 0x24ca2);
    std::vector<std::uint8_t> pixels;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 29; ++row) {
            const auto bytes = memory.read_linear_range(view.destination + plane * 0x1f40U + row * 0x28U, 16);
            if (!bytes) throw std::runtime_error("Production third view destination is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
    assert(to_hex(sha256(pixels)) == (high
        ? "a590b06405191a123e1dad81bd816222cbde2d9de0356dabf25300099b331209"
        : "e35f9a6b47c864d461e5245214d366b6d2b22ac41741a54cfdb3c8bb42d98a2a"));
    if (!high) {
        std::vector<std::uint8_t> glyph;
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t col = 0; col < 3; ++col)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto byte = memory.read_linear_range(graphics.display_base + 0x198dU
                        + row * 0x28U + col + plane * 0x1f40U, 1);
                    if (!byte) throw std::runtime_error("Production third glyph destination is unowned");
                    glyph.push_back((*byte)[0]);
                }
        assert(to_hex(sha256(glyph)) == "56446ff0a19e89cd82918cacf5d3830aa81343dee9f34d7495da76e13020e48c");
    }
    const auto checksum = memory.checksum();
    assert(!advance_deuteros_amiga_production_third_view(previous, graphics, memory).accepted
        && memory.checksum() == checksum);
}
