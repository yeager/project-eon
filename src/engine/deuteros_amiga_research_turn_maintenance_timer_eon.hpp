#pragma once

#include "engine/deuteros_amiga_research_turn_maintenance_scan_eon.hpp"

namespace eon {

struct DeuterosResearchTurnMaintenanceTimerEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, timer = 0, value = 0, stop_before_address = 0;
};

// $237a4 decrements the team timer. On expiry the first random bit
// reduces its value byte when nonzero, and a second draw resets the timer.
[[nodiscard]] inline DeuterosResearchTurnMaintenanceTimerEon
advance_deuteros_research_turn_maintenance_timer(
    const DeuterosResearchTurnMaintenanceScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchTurnMaintenanceTimerEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || !scan.team_found
        || scan.index >= 170 || scan.team_address != 0x197c2U + scan.index * 8U
        || scan.dbra_count != 169U - scan.index || scan.stop_before_address != 0x237a4
        || read(memory, 0x20292, 1) != 0
        || !matches(memory, 0x237a4, 0x34, "f356773038b3a4c19b3e8cd1aebceb0fba76e0d001bb7c8c24e8850827150ad7")
        || !matches(memory, 0x1f42c, 0x26, "0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050"))
        return reject("Deuteros Research maintenance timer lacks owned caller or source");
    const auto kind = read(memory, scan.team_address, 1);
    const auto timer = read(memory, scan.team_address + 4U, 2);
    const auto value = read(memory, scan.team_address + 2U, 1);
    if (!kind || !*kind || (*kind & 0x20U) || !(*kind & 7U) || (*kind & 7U) == 7U
        || !timer || !value) return reject("Deuteros Research maintenance team is unowned");
    auto next = memory;
    unsigned sequence = 0;
    const auto write = [&](std::uint32_t at, Width width, std::uint32_t v) {
        return next.apply({"deuteros-research-maintenance-timer-" + std::to_string(memory.revision())
            + "-" + std::to_string(sequence++), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, v}}}).accepted;
    };
    const auto random = [&]() -> std::optional<std::uint32_t> {
        const auto seed = read(next, 0x1f42a, 2), clock = read(next, 0x20284, 2);
        if (!seed || !clock) return std::nullopt;
        const auto table = read(next, 0x20aa6U + (*seed & 0x3ffeU), 2);
        if (!table) return std::nullopt;
        const auto generated = (*table + *clock) & 0xffffU;
        if (!write(0x1f42a, Width::word, (*seed + generated) & 0xffffU)) return std::nullopt;
        return generated;
    };
    auto next_timer = *timer;
    auto next_value = *value;
    if (*timer) {
        next_timer = *timer - 1U;
    } else {
        const auto loss = random();
        if (!loss) return reject("Deuteros Research maintenance random input is unowned");
        if (next_value) {
            next_value = (next_value - (*loss & 1U)) & 0xffU;
            if (!write(scan.team_address + 2U, Width::byte, next_value))
                return reject("Deuteros Research maintenance value could not be stored");
        }
        const auto reset = random();
        if (!reset) return reject("Deuteros Research maintenance random reset is unowned");
        next_timer = *reset & 15U;
    }
    if (!write(scan.team_address + 4U, Width::word, next_timer))
        return reject("Deuteros Research maintenance timer could not be stored");
    result.index = scan.index; result.timer = next_timer; result.value = next_value;
    result.stop_before_address = 0x237d0; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
