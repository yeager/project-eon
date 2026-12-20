#pragma once

#include "engine/deuteros_amiga_ship_turn_resume_eon.hpp"

namespace eon {

struct DeuterosTurnResearchGateEon {
    bool accepted = false, original_execution_observed = false, interrupted = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0;
};

// After the ship scan returns, $23ce2 calls the unpatched $79e7a
// vector. Its $79e1c target is RTS. A nonzero high byte at $38cba
// returns from the turn before the Research service at $23cf2.
[[nodiscard]] inline DeuterosTurnResearchGateEon advance_deuteros_turn_research_gate(
    const DeuterosTurnShipScanEon& scan, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnResearchGateEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto interrupted = read(memory, 0x38cba, 1);
    if (!scan.accepted || scan.original_execution_observed || !scan.generation || !scan.pulse
        || scan.ship_found || scan.index != 98 || scan.dbra_count != 0xffff
        || scan.stop_before_address != 0x23232 || !interrupted
        || !matches(memory, 0x23cde, 0x1c, "c9d180152b111739cecf7d27fe8473bb5a9b233728e8721e2225d9ac7bd1d4c2")
        || !matches(memory, 0x79e7a, 6, "4e9512400531f770e377d9bb2b0eac2c2e6c4823a37d5341ea3066e5eb71daaa")
        || !matches(memory, 0x79e1c, 8, "b75f7e0b0a7a4a11701c292e515744ceae6d3f3af142704cea56bddb2eccaeb1"))
        return reject("Deuteros turn Research gate lacks its owned return or unpatched vector");
    result.generation = scan.generation; result.pulse = scan.pulse;
    result.interrupted = *interrupted != 0;
    result.stop_before_address = result.interrupted ? 0x23cf0U : 0x23cf2U;
    result.accepted = true;
    return result;
}

} // namespace eon
