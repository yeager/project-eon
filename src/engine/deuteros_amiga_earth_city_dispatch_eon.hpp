#pragma once

#include "engine/deuteros_amiga_earth_city_input_gate_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityDispatchEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, action_target = 0, action_return = 0;
    std::uint16_t pointer_x = 0, pointer_y = 0;
    bool selector_ready = false, action_pending = false, original_execution_observed = false;
};

// $223bc calls the live action pointer; $223f0 reads the pointer
// coordinates for the existing hit-map service. Neither executes a
// target or fabricates a host input event.
[[nodiscard]] inline DeuterosAmigaEarthCityDispatchEonResult
advance_deuteros_amiga_earth_city_dispatch(
    const DeuterosAmigaEarthCityInputGateEonResult& previous,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityDispatchEonResult result;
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
    using Boundary = DeuterosAmigaEarthCityInputBoundary;
    const bool action = previous.boundary == Boundary::action;
    const bool selector = previous.boundary == Boundary::selector;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || !host_event_count || (!action && !selector)
        || previous.stop_before_address != (action ? 0x223bcU : 0x223f0U)
        || !matches(0x223aa, 0x16, "97c858771707df668dd25d26ac64e69b03bcb8d76bbd4f51ba6f694004d4d3af")
        || !matches(0x223bc, 0x24, "7d3189081e6e09cfa0e61fb44a615dd7bab2a46425bcf26431d6e1fc827686d9")
        || !matches(0x223f0, 0x370, "82dadd8a4a30271e9051f57913a6281a9861c0ff5baa44f0b136443932ed922b")
        || read(0x222be, 1) != std::optional<std::uint32_t>{0}
        || read(0x1ffd4, 2) != std::optional<std::uint32_t>{previous.input_word}
        || action != ((previous.input_word & 2U) != 0))
        return reject("Deuteros Earth City dispatch lacks its owned input or caller");
    result.generation = previous.generation;
    result.host_event_count = host_event_count;
    if (selector) {
        const auto x = read(0x1ffc8, 2), y = read(0x1ffce, 2);
        if (!x || !y || *x >= 320U || *y >= 200U)
            return reject("Deuteros Earth City selector coordinates are outside the viewport");
        result.pointer_x = static_cast<std::uint16_t>(*x);
        result.pointer_y = static_cast<std::uint16_t>(*y);
        result.stop_before_address = 0x223f0;
        result.selector_ready = true;
    } else {
        const auto pointer = read(0x222a2, 4);
        if (!pointer || (*pointer && ((*pointer & 1U) || *pointer < 0x13000U || *pointer >= 0x7fa00U)))
            return reject("Deuteros Earth City action pointer is unowned or outside the title stage");
        NativeRuntimeEffectBatch effects{"deuteros-earth-city-dispatch-"
            + std::to_string(previous.generation) + "-" + std::to_string(host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}};
        if (!*pointer) effects.effects.push_back({2,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.action_target = *pointer ? *pointer : 0x36a8cU;
        result.action_return = 0x223de;
        result.stop_before_address = 0x223dc;
        result.action_pending = true;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
