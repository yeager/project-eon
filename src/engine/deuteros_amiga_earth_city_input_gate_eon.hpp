#pragma once

#include "engine/deuteros_amiga_earth_city_callback_return_eon.hpp"

namespace eon {

enum class DeuterosAmigaEarthCityInputBoundary {
    display_stream, changed_display, waiting_for_release, graphics_service, action, selector
};

struct DeuterosAmigaEarthCityInputGateEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t input_word = 0;
    DeuterosAmigaEarthCityInputBoundary boundary = DeuterosAmigaEarthCityInputBoundary::display_stream;
    bool eon_applied = false, original_execution_observed = false;
};

// Follow the local post-action gate only as far as the first pending
// service or input boundary. A held button never generates a release.
[[nodiscard]] inline DeuterosAmigaEarthCityInputGateEonResult
advance_deuteros_amiga_earth_city_input_gate(
    const DeuterosAmigaEarthCityCallbackReturnEonResult& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityInputGateEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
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
    if (!previous.accepted || !previous.returned.eon_returned
        || previous.returned.original_execution_observed || !previous.returned.generation
        || previous.returned.return_address != 0x22390
        || !matches(0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(0x20aa6, 0x1c, "f8c223b9e2a1796b49ac331d7dff389cb8fabccbf47186b3faad216d0798df39")
        || !matches(0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")
        || !matches(0x1f3e0, 0x18, "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
        || !matches(0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(0x20238, 0xe, "6de2c5ae891568f3f3dbb28e97e5a06370b0ab8751a1efa2417bcf78b37032d4"))
        return reject("Deuteros Earth City input gate lacks its owned caller or services");
    const auto gate = read(0x222be, 1), input = read(0x1ffd4, 2);
    if (!gate || *gate > 1 || *gate != previous.input_gate || !input)
        return reject("Deuteros Earth City input gate state changed");
    result.generation = previous.returned.generation;
    result.input_word = static_cast<std::uint16_t>(*input);
    const auto finish = [&](DeuterosAmigaEarthCityInputBoundary boundary, std::uint32_t address) {
        result.boundary = boundary;
        result.stop_before_address = address;
        result.eon_applied = true;
        result.accepted = true;
        return result;
    };
    if (!*gate) {
        const auto mode = read(0x1be86, 1);
        if (!mode || *mode > 1) return reject("Deuteros Earth City display mode is unsupported");
        if (!*mode) return finish(DeuterosAmigaEarthCityInputBoundary::display_stream, 0x1fb9a);
        const auto value = read(0x19d48, 1), detail = read(0x19d1a, 1);
        const auto cached_value = read(0x1be88, 4), cached_detail = read(0x1be8c, 4);
        if (!value || !detail || !cached_value || !cached_detail)
            return reject("Deuteros Earth City display cache is unowned");
        const auto d0 = 0x80000000U | *value;
        const auto d1 = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
        if (*cached_value != d0 || *cached_detail != d1)
            return finish(DeuterosAmigaEarthCityInputBoundary::changed_display, 0x20ad2);
        const auto bypass_wait = read(0x1ee16, 1);
        if (!bypass_wait) return reject("Deuteros Earth City release wait is unowned");
        if (!*bypass_wait && (*input & 3U))
            return finish(DeuterosAmigaEarthCityInputBoundary::waiting_for_release, 0x1f3ea);
        const auto graphics_active = read(0x1ffd8, 1);
        if (!graphics_active) return reject("Deuteros Earth City graphics state is unowned");
        if (!*graphics_active)
            return finish(DeuterosAmigaEarthCityInputBoundary::graphics_service, 0x20238);
    }
    NativeRuntimeEffectBatch effects{"deuteros-earth-city-input-gate-"
        + std::to_string(result.generation), true, {}};
    const auto add = [&effects](std::uint32_t address) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    };
    if (!*gate) add(0x1ffd9); // $2022e after the already-active graphics return.
    add(0x222be);             // $223aa
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    return (*input & 2U) ? finish(DeuterosAmigaEarthCityInputBoundary::action, 0x223bc)
        : finish(DeuterosAmigaEarthCityInputBoundary::selector, 0x223f0);
}

} // namespace eon
