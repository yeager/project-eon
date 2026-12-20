#pragma once

#include "engine/deuteros_amiga_earth_city_after_descriptor_eon.hpp"
#include "engine/deuteros_amiga_callback_action_planar_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityAfterUpdateEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackActionPlanarEonCheckpoint planar;
    std::uint32_t stop_before_address = 0x20d62;
    std::uint64_t generation = 0;
    bool eon_completed = false, original_execution_observed = false;
};

// $20d4e calls $20cba with D0=7. The live $202bc word selects
// the clear or planar branch; both store D0 before $20d54.
// The callback at $20d62 remains pending.
[[nodiscard]] inline DeuterosAmigaEarthCityAfterUpdateEonResult
advance_deuteros_amiga_earth_city_after_update(
    const DeuterosAmigaEarthCityAfterDescriptorEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityAfterUpdateEonResult result;
    const auto code = memory.read_linear_range(0x20d54, 14);
    if (!previous.accepted || !previous.update.eon_completed
        || previous.update.original_execution_observed || !previous.update.generation
        || previous.returned.generation != previous.update.generation
        || previous.records.generation != previous.update.generation
        || previous.update.stop_before_address != 0x20d4e
        || previous.update.generation != graphics.generation
        || !code || to_hex(sha256(*code)) !=
            "c6d1ea61837b7c305e62c1b96302c256e33296a3c42741a829b368ecd9cbd604"
        || memory.read_linear_range(0x222aa, 4)
            != std::optional{std::vector<std::uint8_t>{0, 2, 0x0d, 0x62}}
        || memory.read_linear_range(0x1be86, 1)
            != std::optional{std::vector<std::uint8_t>{1}}
        || !memory.read_linear_range(0x22d34, 2) || !memory.read_linear_range(0x222b2, 4)) {
        result.error = "Deuteros Earth City planar return lacks its owned caller or state";
        return result;
    }
    const auto word = memory.read_linear_range(0x202bc, 2);
    if (!word || (*word)[0] != 0 || ((*word)[1] != 0 && (*word)[1] != 7)) {
        result.error = "Deuteros Earth City planar return has an unsupported prior word";
        return result;
    }
    auto next = memory;
    const auto planar = advance_deuteros_amiga_callback_action_planar_owned(
        previous.update.generation, 0, 7, (*word)[1],
        DeuterosAmigaActionPlanarCaller::earth_city, graphics, next);
    if (!planar.accepted) { result.error = planar.error; return result; }
    const auto cleared = next.apply({"deuteros-earth-city-planar-return-"
        + std::to_string(previous.update.generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222b2},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!cleared.accepted) { result.error = cleared.error; return result; }
    result.planar = planar.checkpoint;
    result.generation = previous.update.generation;
    result.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
