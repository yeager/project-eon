#pragma once

#include "engine/deuteros_amiga_earth_city_input_gate_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityChangedDisplayEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t saved_value = 0, saved_detail = 0, stop_before_address = 0;
    // The two source pushes are held in this local frame, not written to an
    // unowned emulated stack.
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaEarthCityChangedDisplayEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaEarthCityChangedDisplayEonCheckpoint checkpoint;
};

// $20ad2 updates the display cache and saves D1/D0 before the $ac
// stream call. Stream rendering is a separate boundary.
[[nodiscard]] inline DeuterosAmigaEarthCityChangedDisplayEonResult
advance_deuteros_amiga_earth_city_changed_display(
    const DeuterosAmigaEarthCityInputGateEonResult& gate, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityChangedDisplayEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!gate.accepted || !gate.eon_applied || gate.original_execution_observed || !gate.generation
        || gate.boundary != DeuterosAmigaEarthCityInputBoundary::changed_display
        || gate.stop_before_address != 0x20ad2
        || !matches(0x20aa6, 0x1c, "f8c223b9e2a1796b49ac331d7dff389cb8fabccbf47186b3faad216d0798df39")
        || !matches(0x20ad2, 0x1a, "ce2e4a7ffe4e7f110b00155866713d8ce57495cc15d27e2c0a1258131ffceb9d")
        || !matches(0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")) {
        result.error = "Deuteros changed display lacks its owned gate or source";
        return result;
    }
    const auto mode = read(0x1be86, 1), input_gate = read(0x222be, 1);
    const auto value = read(0x19d48, 1), detail = read(0x19d1a, 1);
    const auto cached_value = read(0x1be88, 4), cached_detail = read(0x1be8c, 4);
    if (mode != 1 || input_gate != 0 || !value || !detail || !cached_value || !cached_detail) {
        result.error = "Deuteros changed display state is unowned";
        return result;
    }
    const auto d0 = 0x80000000U | *value;
    const auto d1 = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    if (*cached_value == d0 && *cached_detail == d1) {
        result.error = "Deuteros changed display cache is already current";
        return result;
    }
    const auto applied = memory.apply({"deuteros-earth-city-changed-display-"
        + std::to_string(gate.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, d0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, d1}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {gate.generation, d0, d1, 0x20ae2, true, false};
    result.accepted = true;
    return result;
}

} // namespace eon
