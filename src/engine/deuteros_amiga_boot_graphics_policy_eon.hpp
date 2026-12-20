#pragma once

#include "engine/deuteros_amiga_boot_second_view_eon.hpp"
#include "engine/deuteros_amiga_bootstrap_exec_policy.hpp"

namespace eon {

struct DeuterosAmigaBootGraphicsPolicyResult {
    bool accepted = false;
    std::string error;
    std::array<DeuterosAmigaBootGraphicsReturn, 7> returns{};
    std::uint32_t free_fast_bytes = 0, free_chip_bytes = 0, selected_plane_base = 0;
    bool library_memory_effects_modeled = false, original_execution_observed = false;
};

// Explicit Eon virtual service policy. The bootstrap Exec policy supplies
// the memory budget and token. These returns permit caller stores to proceed
// without asserting Copper or library memory effects.
[[nodiscard]] inline DeuterosAmigaBootGraphicsPolicyResult
prepare_deuteros_amiga_boot_graphics_policy_eon(
    const DeuterosAmigaBootViewLinksEonResult& first,
    const DeuterosAmigaBootstrapExecResources& resources, const NativeRuntimeMemory& memory) {
    DeuterosAmigaBootGraphicsPolicyResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto read = [&memory](std::uint32_t address, std::size_t width) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, width);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto code = memory.read_linear_range(0x13148, 0x68);
    const auto second_code = memory.read_linear_range(0x131b0, 0x116);
    if (!first.accepted || first.original_execution_observed || !first.generation
        || first.generation != resources.generation || first.stop_before_address != 0x13154
        || first.view != 0x12e00 || first.bitmap != 0x12e3a)
        return reject("Deuteros boot graphics policy lacks its first View checkpoint");
    if (!resources.graphics_library_token || read(0x12fec, 4) != resources.graphics_library_token)
        return reject("Deuteros boot graphics policy lacks its owned token");
    if (!code || to_hex(sha256(*code)) != "74a8f4b9101270d7d320be7af217968eaf750ec0c2bf6f7a6f9796989b902490") {
        result.error = "Deuteros boot graphics policy first caller hash differs: "
            + (code ? to_hex(sha256(*code)) : std::string("unowned"));
        return result;
    }
    if (!second_code || to_hex(sha256(*second_code)) != "b5e0362f277445895c590225f52c6e653fc239450efb0d81814287ec1e101d14")
        return reject("Deuteros boot graphics policy second caller hash differs");
    if (read(0x12e00, 4) != 0x12e12 || read(0x12e36, 4) != 0x12e62
        || read(0x12e66, 4) != 0x12e3a)
        return reject("Deuteros boot graphics policy first View links differ");
    if (read(0x12f00, 4) != 0 || read(0x12ff0, 4) != 0)
        return reject("Deuteros boot graphics policy second View preimage differs");
    const auto base = read(0x12ff4, 4);
    const auto expected_base = resources.free_fast_bytes != 0
        && !(resources.free_chip_bytes & 0x80000000U) && resources.free_chip_bytes >= 0x80000U
        ? 0x8ab00U : 0xab00U;
    if (!base || *base != expected_base)
        return reject("Deuteros boot graphics policy contradicts the virtual memory budget");
    constexpr std::array<std::uint32_t, 7> calls{0x13154, 0x13188, 0x1319a, 0x131a6, 0x131bc, 0x131cc, 0x13202};
    constexpr std::array<std::int16_t, 7> vectors{-0xc6, -0xd8, -0xd2, -0xde, -0x168, -0xcc, -0x186};
    for (std::size_t i = 0; i < calls.size(); ++i) {
        if (read(calls[i], 2) != 0x4eaeU
            || read(calls[i] + 2, 2) != static_cast<std::uint16_t>(vectors[i]))
            return reject("Deuteros boot graphics policy has an unsupported vector");
        result.returns[i] = {calls[i], calls[i] + 4U, resources.graphics_library_token, vectors[i]};
    }
    result.free_fast_bytes = resources.free_fast_bytes;
    result.free_chip_bytes = resources.free_chip_bytes;
    result.selected_plane_base = *base;
    result.accepted = true;
    return result;
}

} // namespace eon
