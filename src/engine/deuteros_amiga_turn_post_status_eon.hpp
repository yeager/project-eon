#pragma once

#include "engine/deuteros_amiga_turn_secondary_status_scan_eon.hpp"

namespace eon {

struct DeuterosTurnSecondaryStatusTimerEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, stop_before_address = 0;
};

// $238f6 processes the secondary record's phase and timer. Kind two
// has a separate dispatch; a timer reaching zero calls $2383a.
[[nodiscard]] inline DeuterosTurnSecondaryStatusTimerEon advance_deuteros_turn_secondary_status_timer(
    const DeuterosTurnSecondaryStatusScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosTurnSecondaryStatusTimerEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || !scan.record_found || scan.index >= 144
        || scan.record_address != 0x1aca6U + scan.index * 0x1cU || scan.stop_before_address != 0x238f6
        || !scan.counter || read(memory, 0x1bf30, 1) != scan.counter
        || !matches(memory, 0x238f6, 0x40, "f132c19a621132441866f5f2064b08883b86c130ea9569ee16a6f7efca592c62")
        || !matches(memory, 0x23936, 0x50, "9baf771c23dc5f2ec4527950f5840193918b24f119ef784c2afcd33654868aba"))
        return reject("Deuteros secondary status timer lacks its owned caller or source");
    const auto at = scan.record_address;
    const auto kind = read(memory, at + 3U, 1), category = read(memory, at + 2U, 1);
    const auto value = read(memory, at + 6U, 1), timer = read(memory, at + 8U, 2);
    const auto flags7 = read(memory, at + 7U, 1), flags15 = read(memory, at + 15U, 1);
    if (!kind || !*kind || !category || !value || !timer || !flags7 || !flags15)
        return reject("Deuteros secondary status record is unowned or inactive");
    const auto mask = read(memory, 0x3680cU + ((*category * 2U) & 0xffU), 1);
    if (!mask) return reject("Deuteros secondary status phase mask is unowned");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-secondary-status-timer-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&effects](std::uint32_t address, Width width, std::uint32_t data) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, data});
    };
    const bool shifted = !(*mask & scan.counter) && *value == 1;
    if (!(*mask & scan.counter) && *value) {
        put(at + 6U, Width::byte, *value - 1U);
        if (shifted) {
            put(at + 7U, Width::byte, *flags7 & ~0x40U);
            put(at + 15U, Width::byte, (*flags15 & ~4U) | ((*flags15 & 4U) ? 2U : 0U));
        }
    }
    std::uint32_t stop = 0x23936;
    auto adjusted = shifted ? (*timer << 1U) & 0xffffU : *timer;
    if (*kind != 2) {
        if (adjusted) {
            stop = adjusted == 1 ? 0x2397aU : 0x23986U;
            --adjusted;
        } else stop = 0x23986;
    }
    // Publish the combined shift and decrement once. A batch cannot
    // contain overlapping writes to the same timer word.
    if (shifted || adjusted != *timer) put(at + 8U, Width::word, adjusted);
    if (!effects.effects.empty()) {
        const auto applied = next.apply(effects);
        if (!applied.accepted) return reject(applied.error);
    }
    result.index = scan.index; result.stop_before_address = stop; result.accepted = true;
    memory = std::move(next);
    return result;
}

// $23986 resumes the existing secondary loop. The original counter is
// retained while the remaining records are checked.
[[nodiscard]] inline DeuterosTurnSecondaryStatusScanEon resume_deuteros_turn_secondary_status_scan(
    const DeuterosTurnSecondaryStatusTimerEon& timer, const DeuterosTurnSecondaryStatusScanEon& scan,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnSecondaryStatusScanEon result;
    if (!timer.accepted || timer.original_execution_observed || timer.stop_before_address != 0x23986
        || !scan.accepted || !scan.record_found || timer.index != scan.index || scan.index >= 144
        || read(memory, 0x1bf30, 1) != scan.counter
        || !matches(memory, 0x23986, 0xa, "ec827ec77590a576b70e6f95c0d4f409c368b6fa7ae65b0fcff0b3760c5ae93b")) return result;
    auto index = scan.index + 1U;
    for (; index < 144; ++index) {
        const auto kind = read(memory, 0x1aca9U + index * 0x1cU, 1);
        if (!kind) return {};
        if (*kind) break;
    }
    result.index = index; result.record_found = index < 144;
    result.record_address = 0x1aca6U + index * 0x1cU; result.counter = scan.counter;
    result.stop_before_address = result.record_found ? 0x238f6U : 0x23990U;
    result.accepted = true;
    return result;
}

struct DeuterosTurnFinalStatusScanEon {
    bool accepted = false, original_execution_observed = false, record_found = false;
    std::uint32_t index = 0, record_address = 0, stop_before_address = 0;
};

// The empty secondary loop reaches $23990. The last 16 records have
// a distinct $22-byte stride and stop before the populated-record service.
[[nodiscard]] inline DeuterosTurnFinalStatusScanEon advance_deuteros_turn_final_status_scan(
    const DeuterosTurnSecondaryStatusScanEon& previous, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnFinalStatusScanEon result;
    if (!previous.accepted || previous.original_execution_observed || previous.record_found
        || previous.index != 144 || previous.record_address != 0x1bc66 || previous.stop_before_address != 0x23990
        || !previous.counter || read(memory, 0x1bf30, 1) != previous.counter
        || !matches(memory, 0x23990, 0x14, "812c7233a07df1a8f9022130455b2a8fac895fb8d206943ecc5336382c5bb402")
        || !matches(memory, 0x23aec, 0xc, "9da31a26277717f1d4dc67b13aa90131501fcc6347de7ffd9344dcf60a1024c0")) return result;
    std::uint32_t index = 0;
    for (; index < 16; ++index) {
        const auto kind = read(memory, 0x1bc69U + index * 0x22U, 1);
        if (!kind) return {};
        if (*kind) break;
    }
    result.index = index; result.record_found = index < 16;
    result.record_address = 0x1bc66U + index * 0x22U;
    result.stop_before_address = result.record_found ? 0x239a4U : 0x23af6U;
    result.accepted = true;
    return result;
}

} // namespace eon
