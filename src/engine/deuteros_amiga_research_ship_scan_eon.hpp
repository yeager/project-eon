#pragma once

#include "engine/deuteros_amiga_research_skill_display_eon.hpp"

namespace eon {

struct DeuterosResearchShipScanEon {
    bool accepted = false, original_execution_observed = false, ship_found = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t index = 0, ship_address = 0, dbra_count = 0, stop_before_address = 0;
};

namespace deuteros_research_ship_scan_detail {
// $23602 selects ship mode and scans the 98 records. $23638 calls
// $232e0 for each qualifying record. Stop before that call.
[[nodiscard]] inline DeuterosResearchShipScanEon scan(std::uint64_t generation, std::uint64_t pulse,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchShipScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!generation || !pulse
        || !matches(memory, 0x23602, 0x48, "ec6551b3e0e94b6303278121f5fa9d4ba4d6643e622ac7cc8261c71568885858"))
        return reject("Deuteros Research ship scan lacks its owned source");
    unsigned index = 0;
    for (; index < 98; ++index) {
        const auto ship = 0x13810U + index * 0xf6U;
        const auto flags = read(memory, ship + 0xf1U, 1);
        if (!flags) return reject("Deuteros Research ship flags are unowned");
        if (*flags & 0x80U) continue;
        const auto word = read(memory, ship, 2), stage = read(memory, ship + 3U, 1);
        if (!word || !stage) return reject("Deuteros Research ship status is unowned");
        if ((*word & 0x8000U) || *stage) break;
    }
    const auto applied = memory.apply({"deuteros-research-ship-scan-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x232de}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 1}}});
    if (!applied.accepted) return reject(applied.error);
    result.generation = generation; result.pulse = pulse; result.index = index;
    result.ship_found = index < 98; result.ship_address = 0x13810U + index * 0xf6U;
    result.dbra_count = result.ship_found ? 97U - index : 0xffffU;
    result.stop_before_address = result.ship_found ? 0x23638U : 0x23648U;
    result.accepted = true;
    return result;
}

template<class Receipt>
[[nodiscard]] inline DeuterosResearchShipScanEon after_return(const Receipt& previous, NativeRuntimeMemory& memory) {
    if (!previous.accepted || previous.original_execution_observed || previous.stop_before_address != 0x23602)
        return {};
    return scan(previous.generation, previous.pulse, memory);
}
} // namespace deuteros_research_ship_scan_detail

[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosTurnResearchTeamEntryEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosResearchTeamProgressEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosResearchTeamProgressCarryEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosResearchTeamSkillReturnEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosResearchTeamSkillEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosResearchSkillDisplayEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}
[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan(
    const DeuterosResearchTeamStatusEntryEon& previous, NativeRuntimeMemory& memory) {
    return deuteros_research_ship_scan_detail::after_return(previous, memory);
}

} // namespace eon
