#pragma once

#include "engine/deuteros_amiga_earth_city_changed_display_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_earth_city_changed_display(
    const eon::DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto original_checksum = memory.checksum();
    auto staged = memory;
    auto entry = previous;
    entry.input_gate = 0;
    const auto linear = [](std::uint32_t address) {
        return NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, address};
    };
    assert(staged.apply({"test-earth-city-changed-display-state", true, {
        {1, linear(0x222be), MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, linear(0x1be86), MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
        {3, linear(0x1be88), MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto gate = advance_deuteros_amiga_earth_city_input_gate(entry, staged);
    assert(gate.accepted && gate.boundary == DeuterosAmigaEarthCityInputBoundary::changed_display);
    auto damaged = staged;
    const auto code = damaged.read_linear_range(0x20ad2, 1);
    assert(code);
    assert(damaged.apply({"test-earth-city-changed-display-damaged", true, {{1, linear(0x20ad2),
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*code)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_earth_city_changed_display(gate, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto value = staged.read_linear_range(0x19d48, 1);
    const auto detail = staged.read_linear_range(0x19d1a, 1);
    assert(value && detail);
    const auto outcome = advance_deuteros_amiga_earth_city_changed_display(gate, staged);
    assert(outcome.accepted && outcome.checkpoint.eon_applied
        && !outcome.checkpoint.original_execution_observed
        && outcome.checkpoint.stop_before_address == 0x20ae2
        && outcome.checkpoint.saved_value == (0x80000000U | (*value)[0])
        && outcome.checkpoint.saved_detail == 0xf0U + ((*detail)[0] == 0 ? 1U + ((*value)[0] != 0 ? 1U : 0U) : 0U));
    const auto cached = staged.read_linear_range(0x1be88, 8);
    assert(cached && (*cached)[0] == 0x80 && (*cached)[3] == (*value)[0]
        && (*cached)[4] == 0 && (*cached)[5] == 0 && (*cached)[6] == 0
        && (*cached)[7] == outcome.checkpoint.saved_detail);
    const auto applied_checksum = staged.checksum();
    assert(!advance_deuteros_amiga_earth_city_changed_display(gate, staged).accepted
        && staged.checksum() == applied_checksum && memory.checksum() == original_checksum);
}
