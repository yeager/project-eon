#pragma once

#include "engine/deuteros_amiga_turn_post_queue_record_display_eon.hpp"

namespace eon {

// $36186 returns to $35e7e. The saved DBRA count corresponds to the
// current queue index, so resume at the following byte, never at zero.
[[nodiscard]] inline DeuterosTurnPostQueueScanEon resume_deuteros_turn_post_queue_scan(
    const DeuterosTurnPostQueueRecordDisplayEon& display, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueScanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!display.accepted || display.original_execution_observed || display.index >= 160
        || display.stop_before_address != 0x36186
        || read(memory, 0x1be90U + display.index, 1) != 0
        || read(memory, 0x1965aU + display.index, 1) != 0
        || !matches(memory, 0x35e02, 0x8c, "c74c2adfc1b88e8f598315162035b61c3d7c255824c5190ad182f6f1d413c350")
        || !matches(memory, 0x36184, 4, "7abfb904cbd3af3d8cdf7685cf314e5f92cfb9cd1a9e72899967c7856d866b8f"))
        return reject("Deuteros post-queue resume lacks its owned return or source");
    NativeRuntimeEffectBatch effects{"deuteros-post-queue-resume-" + std::to_string(memory.revision()), true, {}};
    const auto clear = [&effects](std::uint32_t index, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be90U + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto finish = [&](std::uint32_t index, std::uint32_t stop) {
        if (!effects.effects.empty()) {
            const auto applied = memory.apply(effects);
            if (!applied.accepted) return reject(applied.error);
        }
        result.index = index; result.stop_before_address = stop; result.accepted = true;
        return result;
    };
    for (unsigned index = display.index + 1U; index < 160; ++index) {
        const auto value = read(memory, 0x1be90U + index, 1);
        if (!value) return reject("Deuteros resumed post-status queue entry is unowned");
        if (!*value) continue;
        if (*value & 0x80U) { clear(index, *value & 0x7fU); continue; }
        const auto ship = read(memory, 0x1965aU + index, 1);
        if (!ship) return reject("Deuteros resumed post-status queue index is unowned");
        if (!*ship || *ship > 98) return finish(index, 0x35e38);
        const auto type = read(memory, 0x13810U + (*ship - 1U) * 0xf6U + 0xeeU, 1);
        if (!type) return reject("Deuteros resumed post-status record is unowned");
        if (*type < 8 || (*type >= 9 && *value >= 15)) continue;
        clear(index, 0);
        const auto selected = read(memory, 0x19d48, 1);
        if (!selected) return reject("Deuteros resumed post-status selection is unowned");
        if (index == *selected) {
            const auto mode = read(memory, 0x1be86, 1);
            if (!mode) return reject("Deuteros resumed post-status mode is unowned");
            if (*mode && *mode < 5) return finish(index, 0x35e72);
        }
        return finish(index, 0x35e78);
    }
    return finish(160, 0x23d2e);
}

} // namespace eon
