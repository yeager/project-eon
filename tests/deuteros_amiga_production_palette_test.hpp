#pragma once

#include "engine/deuteros_amiga_production_palette_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_palette(
    const eon::DeuterosAmigaProductionEntryPrefixEon& entry,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& live) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-production-palette-live-cells", true, {}};
    const auto contains = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
        return address >= start && address - start < size;
    };
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (contains(address, 0x25130, 10) || contains(address, 0x24c60, 0x1e)
            || contains(address, 0x41170, 0x46) || contains(address, 0x410e2, 6)
            || contains(address, 0x4115b, 1) || contains(address, 0x12fec, 4)
            || contains(address, 0x1ed24, 16)) {
            seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, cell.value});
        }
    }
    if (!memory.apply(seed).accepted) throw std::runtime_error("Production palette fixture seed failed");
    const auto original = memory.read_linear_range(0x1ed24, 16);
    const auto source = memory.read_linear_range(0x410e2, 6);
    if (!original || !source) throw std::runtime_error("Production palette fixture lacks live cells");
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(0x410e2, 1);
    assert(byte);
    assert(damaged.apply({"test-production-palette-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x410e2},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*byte)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_palette(entry, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto palette = advance_deuteros_amiga_production_palette(entry, graphics, memory);
    if (!palette.accepted) throw std::runtime_error("Production palette fixture: " + palette.error);
    assert(palette.eon_load_rgb4 && !palette.original_execution_observed
        && palette.stop_before_address == 0x24c6a && palette.generation == entry.generation
        && palette.selection_sequence == entry.selection_sequence
        && palette.host_event_count == entry.host_event_count);
    const auto output = memory.read_linear_range(0x1ed24, 16);
    assert(output && std::equal(original->begin(), original->begin() + 10, output->begin())
        && std::equal(source->begin(), source->end(), output->begin() + 10));
    const auto checksum = memory.checksum();
    assert(!advance_deuteros_amiga_production_palette(entry, graphics, memory).accepted
        && memory.checksum() == checksum);
}
