#pragma once

#include "engine/deuteros_amiga_earth_city_right_return_eon.hpp"

#include <cassert>

// Use the live Earth City gate and graphics capability. The private pointer
// override exercises the fallback branch, without claiming the original
// selected that branch for every right press.
inline void test_deuteros_amiga_earth_city_right_return(
    const eon::DeuterosAmigaEarthCityInputGateEonResult& gate,
    const eon::DeuterosAmigaGraphicsEonCompatibilityService& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    if (!gate.accepted || gate.boundary != DeuterosAmigaEarthCityInputBoundary::action) return;
    auto private_memory = memory;
    auto private_graphics = graphics;
    assert(private_memory.apply({"test-earth-city-right-fallback", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222a2},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto dispatch = advance_deuteros_amiga_earth_city_dispatch(
        gate, gate.generation + 1U, private_memory);
    assert(dispatch.accepted && dispatch.action_target == 0x36a8c);
    const auto before = private_memory.checksum();
    auto detached = dispatch;
    ++detached.generation;
    assert(!advance_deuteros_amiga_earth_city_right_return(
        detached, private_graphics, private_memory).accepted);
    assert(private_memory.checksum() == before);
    const auto returned = advance_deuteros_amiga_earth_city_right_return(
        dispatch, private_graphics, private_memory);
    if (!returned.accepted) throw std::runtime_error("Earth City right return: " + returned.error);
    assert(returned.eon_graphics_completed && !returned.original_execution_observed);
    const auto pointer = private_memory.read_linear_range(0x1301a, 4);
    assert(pointer);
    std::uint32_t address = 0;
    for (const auto byte : *pointer) address = (address << 8U) | byte;
    const auto word = private_memory.read_linear_range(address, 2);
    assert(word);
    assert(returned.stop_before_address == (((*word)[1] & 2U) ? 0x36aa2U : 0x223deU));
}
