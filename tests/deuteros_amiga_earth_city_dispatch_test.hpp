#pragma once

#include "engine/deuteros_amiga_earth_city_dispatch_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_earth_city_dispatch(
    const eon::DeuterosAmigaEarthCityCallbackReturnEonResult& previous,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    for (const std::uint32_t input : {0U, 2U}) {
        auto branch = memory;
        auto entry = previous;
        entry.input_gate = 1;
        assert(branch.apply({"test-earth-city-dispatch-input-" + std::to_string(input), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, input},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222a2},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x20d62}}}).accepted);
        const auto gate = advance_deuteros_amiga_earth_city_input_gate(entry, branch);
        assert(gate.accepted);
        const auto before = branch.checksum();
        assert(!advance_deuteros_amiga_earth_city_dispatch(gate, 0, branch).accepted);
        assert(branch.checksum() == before);
        const auto dispatched = advance_deuteros_amiga_earth_city_dispatch(gate, 100 + input, branch);
        if (!dispatched.accepted) throw std::runtime_error("Deuteros Earth City dispatch: " + dispatched.error);
        if (input) {
            assert(dispatched.action_pending && dispatched.action_target == 0x20d62
                && dispatched.action_return == 0x223de && dispatched.stop_before_address == 0x223dc);
            assert((branch.read_linear_range(0x3f77c, 2) == std::optional{std::vector<std::uint8_t>{0, 0}}));
        } else {
            assert(dispatched.selector_ready && dispatched.stop_before_address == 0x223f0);
            assert(branch.checksum() == before);
        }
    }
}
