#pragma once

#include "engine/deuteros_amiga_research_ship_scan_eon.hpp"

namespace eon {

struct DeuterosResearchShipStatusTickEon {
    bool accepted = false, original_execution_observed = false, carry = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t ship_index = 0, fraction = 0, stop_before_address = 0;
};

// In ship mode, the signed status word selects $23420. Admit the
// nonzero-stage fractional tick and stop at its carry boundary.
[[nodiscard]] inline DeuterosResearchShipStatusTickEon advance_deuteros_research_ship_status_tick(
    const DeuterosResearchShipScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchShipStatusTickEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || !scan.ship_found || !scan.generation || !scan.pulse
        || scan.stop_before_address != 0x23638 || scan.index >= 98 || scan.dbra_count != 97U - scan.index
        || scan.ship_address != 0x13810U + scan.index * 0xf6U || read(memory, 0x232de, 1) != 1
        || !matches(memory, 0x232e0, 0xe, "e7869c044a3a3d6dbd739b53ce937f0fdd2dfacce405bb5471c934fa718a73e2")
        || !matches(memory, 0x23420, 0x14, "80faf5d4ccebf81a73cd313629f71f021b97e2ca5d77e9b0bf3fdea90814d026")
        || !matches(memory, 0x2362e, 0x10, "06ec2232e7eb4757894ab58c9257b2dbcffab6d763f7ad8ceec7ac488226b009"))
        return reject("Deuteros Research ship tick lacks its owned caller or source");
    const auto flags = read(memory, scan.ship_address + 0xf1U, 1);
    const auto word = read(memory, scan.ship_address, 2), stage = read(memory, scan.ship_address + 3U, 1);
    const auto fraction = read(memory, scan.ship_address + 5U, 1);
    if (!flags || (*flags & 0x80U) || !word || !stage || !fraction || (*word && !(*word & 0x8000U)))
        return reject("Deuteros Research ship tick is outside the owned signed-status path");
    result.generation = scan.generation; result.pulse = scan.pulse; result.ship_index = scan.index;
    result.fraction = *fraction;
    if (!*word) result.stop_before_address = 0x2363c;
    else if (!*stage) result.stop_before_address = 0x23502;
    else {
        const auto sum = *fraction + 0x80U;
        const auto applied = memory.apply({"deuteros-research-ship-tick-" + std::to_string(scan.generation)
            + "-" + std::to_string(scan.pulse) + "-" + std::to_string(scan.index), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, scan.ship_address + 5U},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, sum & 0xffU}}});
        if (!applied.accepted) return reject(applied.error);
        result.fraction = sum & 0xffU; result.carry = sum > 0xffU;
        result.stop_before_address = result.carry ? 0x23434U : 0x2363cU;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
