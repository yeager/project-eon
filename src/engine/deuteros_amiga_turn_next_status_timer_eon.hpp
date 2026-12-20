#pragma once

#include "engine/deuteros_amiga_turn_next_status_scan_eon.hpp"

namespace eon {

struct DeuterosTurnNextStatusTimerEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, timer = 0, stop_before_address = 0;
};

// $23880 decrements the record timer. A masked phase can also decrement
// the byte at +6. Stop before the expiry transformation or external service.
[[nodiscard]] inline DeuterosTurnNextStatusTimerEon advance_deuteros_turn_next_status_timer(
    const DeuterosTurnNextStatusScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosTurnNextStatusTimerEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || !scan.record_found || scan.index >= 98
        || scan.record_address != 0x1a376U + scan.index * 0x18U || scan.stop_before_address != 0x23880
        || read(memory, 0x1bf30, 1) != scan.counter
        || !matches(memory, 0x23880, 0x2a, "1f3e28485210d955943d01073417f1e74d5596a59290e81ce57f9e0dda2dc48a")
        || !matches(memory, 0x238c6, 4, "9937faa0995c22975102a7c7ee2123a610d54954d782c32f5b2a0d3f4cbd3995"))
        return reject("Deuteros next status timer lacks owned caller or source");
    const auto kind = read(memory, scan.record_address + 3U, 1);
    const auto timer = read(memory, scan.record_address + 8U, 2);
    const auto category = read(memory, scan.record_address + 2U, 1);
    if (!kind || !*kind || !timer || !*timer || !category)
        return reject("Deuteros next status record is unowned or inactive");
    const auto mask = read(memory, 0x3680cU + ((*category * 2U) & 0xffU), 1);
    if (!mask) return reject("Deuteros next status phase mask is unowned");
    const auto next_timer = *timer - 1U;
    std::uint32_t stop = next_timer ? 0x238d6U : 0x238caU;
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-next-status-timer-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(scan.record_address + 8U, Width::word, next_timer);
    if (!(*mask & scan.counter)) {
        const auto value = read(memory, scan.record_address + 6U, 1);
        if (!value) return reject("Deuteros next status value is unowned");
        if (*value) {
            const auto reduced = *value - 1U;
            add(scan.record_address + 6U, Width::byte, reduced);
            if (!reduced) stop = 0x238aa;
        }
    }
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.index = scan.index; result.timer = next_timer;
    result.stop_before_address = stop; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
