#pragma once

#include "engine/deuteros_amiga_earth_city_graphics_service_eon.hpp"

#include <cassert>

// Invoke with the live graphics-service boundary after a real release.
inline void test_deuteros_amiga_earth_city_graphics_service(
    const eon::DeuterosAmigaEarthCityInputGateEonResult& gate,
    const eon::DeuterosAmigaGraphicsEonCompatibilityService& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto private_graphics = graphics;
    auto detached = gate;
    detached.eon_applied = false;
    assert(!advance_deuteros_amiga_earth_city_graphics_service(
        detached, private_graphics, private_memory).accepted);
    assert(private_memory.checksum() == checksum);
    auto damaged = memory;
    const auto source = damaged.read_linear_range(0x20238, 1);
    assert(source);
    assert(damaged.apply({"test-earth-city-graphics-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20238},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*source)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_earth_city_graphics_service(
        gate, private_graphics, damaged).accepted && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_earth_city_graphics_service(gate, private_graphics, private_memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Earth City graphics: " + result.error);
    assert(result.eon_sprite_updated && !result.original_graphics_return_observed
        && result.resumed.eon_applied && result.resumed.generation == gate.generation
        && result.resumed.boundary == DeuterosAmigaEarthCityInputBoundary::selector
        && result.resumed.stop_before_address == 0x223f0);
    const auto flag = private_memory.read_linear_range(0x1ffd8, 2);
    assert(flag && (*flag)[0] == 1 && (*flag)[1] == 0 && memory.checksum() == checksum);
}
