#pragma once

#include "engine/deuteros_amiga_turn_ship_scan_eon.hpp"

namespace eon {

struct DeuterosShipTurnStatusEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t ship_index = 0, next_ship_address = 0, dbra_count = 0, stop_before_address = 0;
};

// $23234 updates the sixteen status timers of the selected ship. The
// caller resumes at $23228 after the subroutine returns.
[[nodiscard]] inline DeuterosShipTurnStatusEon advance_deuteros_ship_turn_status(
    const DeuterosTurnShipScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosShipTurnStatusEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || !scan.ship_found || !scan.generation || !scan.pulse
        || scan.stop_before_address != 0x23224 || scan.index >= 98
        || scan.ship_address != 0x13810U + scan.index * 0xf6U || scan.dbra_count != 97U - scan.index
        || scan.timer_base != scan.ship_address + 0x8cU
        || !matches(memory, 0x23234, 0xa8, "f79ae0e71e4c30dc2976006226517043a840e226410cd89f4668ff25c3709a07")
        || !matches(memory, 0x1f42c, 0x26, "0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050"))
        return reject("Deuteros ship status lacks its owned caller or source");
    const auto state = read(memory, scan.ship_address + 0xf0U, 1);
    const auto flags = read(memory, scan.ship_address + 0xf1U, 1);
    const auto route = read(memory, scan.ship_address + 0x36U, 1);
    const auto mask = read(memory, scan.timer_base + 4U, 2), factor = read(memory, scan.timer_base + 3U, 1);
    if (!state || *state < 3 || !flags || (*flags & 0x80U) || !route || !mask || !factor
        || scan.destination_base != scan.ship_address + ((*route & 0x40U) ? 0x36U : 0xacU))
        return reject("Deuteros ship status caller state changed");
    auto next = memory;
    unsigned sequence = 0;
    const auto write = [&next, &sequence, &scan](std::uint32_t at, std::uint32_t value) {
        return next.apply({"deuteros-ship-turn-status-" + std::to_string(scan.generation) + "-"
            + std::to_string(scan.pulse) + "-" + std::to_string(scan.index) + "-" + std::to_string(sequence++),
            true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, Width::word,
                NativeRuntimeByteOrder::big_endian, value & 0xffffU}}}).accepted;
    };
    const auto random = [&]() -> std::optional<std::uint32_t> {
        const auto seed = read(next, 0x1f42a, 2), clock = read(next, 0x20284, 2);
        if (!seed || !clock) return std::nullopt;
        const auto entry = read(next, 0x20aa6U + (*seed & 0x3ffeU), 2);
        if (!entry) return std::nullopt;
        const auto value = (*entry + *clock) & 0xffffU;
        if (!write(0x1f42a, *seed + value)) return std::nullopt;
        return value;
    };
    unsigned timer_index = 0;
    for (unsigned i = 0; i < 16; ++i) {
        if (!(*mask & (1U << i))) continue;
        const auto at = scan.timer_base + 6U + timer_index++ * 2U;
        const auto timer = read(next, at, 2), parameter = read(next, 0x1c398U + i * 2U, 2);
        if (!timer || !parameter) return reject("Deuteros ship status record is unowned");
        if (!(*timer & 0x8000U)) {
            std::uint32_t value = *timer ? *timer - 1U : 0U;
            if (!value) {
                const auto generated = random();
                if (!generated) return reject("Deuteros ship random table is unowned");
                value = ((*generated & 0x7fffU) * (*parameter & 0xffU)) | 0x8032U;
            }
            if (!write(at, value)) return reject("Deuteros ship timer could not be stored");
        }
        if (!(*factor & 2U)) continue;
        const auto current = read(next, at, 2);
        if (!current) return reject("Deuteros ship timer is unowned");
        const auto increment = ((*parameter & 0xff00U) * *factor) >> 8U;
        const auto low = *current & 0x7fffU;
        if (low < increment) {
            const auto generated = random();
            if (!generated || !write(at, (*generated & 7U) * (*parameter & 0xffU)))
                return reject("Deuteros ship random timer could not be stored");
            continue;
        }
        const auto target = scan.destination_base + 2U + i * 2U;
        const auto previous = read(next, target, 2);
        if (!previous || !write(at, (low - increment) | 0x8000U))
            return reject("Deuteros ship accumulation is unowned");
        const auto total = (*previous + increment) & 0xffffU;
        if (!write(target, total >= 50000U ? 50000U : total))
            return reject("Deuteros ship accumulation could not be stored");
    }
    result.generation = scan.generation; result.pulse = scan.pulse; result.ship_index = scan.index;
    result.next_ship_address = scan.ship_address + 0xf6U; result.dbra_count = scan.dbra_count;
    result.stop_before_address = 0x23228; result.accepted = true;
    memory = std::move(next); return result;
}

} // namespace eon
