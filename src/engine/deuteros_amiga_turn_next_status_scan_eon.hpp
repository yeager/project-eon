#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_resume_eon.hpp"

namespace eon {

struct DeuterosTurnNextStatusScanEon {
    bool accepted = false, original_execution_observed = false, record_found = false;
    std::string error;
    std::uint32_t index = 0, record_address = 0, counter = 0, stop_before_address = 0;
};

namespace deuteros_turn_next_status_detail {
// The caller overloads admit the source-level return path. No physical
// stack is read or synthesized.
[[nodiscard]] inline DeuterosTurnNextStatusScanEon scan(NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnNextStatusScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto counter = read(memory, 0x1bf30, 1);
    if (!counter
        || !matches(memory, 0x237d6, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x23cfa, 8, "f73e4298152d670c1d66fb50221d20e7e5a6bb635d81dfb3484728415b6ad8c7")
        || !matches(memory, 0x2384e, 0x32, "145a758b91401a686b1d0dd7cfd97a39b92e65c0d255314dbbbf9209e1b04452")
        || !matches(memory, 0x238d6, 0xa, "af2e2bcc5480a62ac33794964a88e6f18e08861bbc0962e646deb4320a2ec556"))
        return reject("Deuteros next status scan lacks owned caller or source");
    auto next_counter = (*counter + 1U) & 0xffU;
    if (!next_counter) ++next_counter;
    unsigned index = 0;
    for (; index < 98; ++index) {
        const auto address = 0x1a376U + index * 0x18U;
        const auto kind = read(memory, address + 3U, 1);
        if (!kind) return reject("Deuteros next status record is unowned");
        if (!*kind) continue;
        const auto timer = read(memory, address + 8U, 2);
        if (!timer) return reject("Deuteros next status timer is unowned");
        if (*timer) break;
    }
    const auto applied = memory.apply({"deuteros-next-status-scan-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1bf30},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, next_counter}}});
    if (!applied.accepted) return reject(applied.error);
    result.index = index; result.record_found = index < 98;
    result.record_address = 0x1a376U + index * 0x18U;
    result.counter = next_counter;
    result.stop_before_address = result.record_found ? 0x23880U : 0x238e0U;
    result.accepted = true;
    return result;
}
} // namespace deuteros_turn_next_status_detail

[[nodiscard]] inline DeuterosTurnNextStatusScanEon advance_deuteros_turn_next_status_scan(
    const DeuterosResearchTurnMaintenanceScanEon& maintenance, NativeRuntimeMemory& memory) {
    if (!maintenance.accepted || maintenance.original_execution_observed || maintenance.team_found
        || maintenance.index != 170 || maintenance.dbra_count != 0xffff
        || maintenance.stop_before_address != 0x237d6) return {};
    return deuteros_turn_next_status_detail::scan(memory);
}

// $2376c returns immediately when the maintenance flag is clear. The
// caller then reaches the same $23cfe BSR without entering the scan.
[[nodiscard]] inline DeuterosTurnNextStatusScanEon advance_deuteros_turn_next_status_scan(
    const DeuterosResearchTurnStatusReturnEon& status, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!status.accepted || status.original_execution_observed || status.maintenance_pending
        || status.stop_before_address != 0x23cfe || read(memory, 0x20292, 1) != 0
        || !matches(memory, 0x2376c, 0xa, "8c0f8ca166de460ba596edfd060a56f376dd278f9b02bb69e695c4ccfd7687e6"))
        return {};
    return deuteros_turn_next_status_detail::scan(memory);
}

} // namespace eon
