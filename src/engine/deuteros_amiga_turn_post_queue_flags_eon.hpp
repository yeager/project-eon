#pragma once

#include "engine/deuteros_amiga_turn_post_queue_complete_eon.hpp"

namespace eon {

struct DeuterosTurnPostQueueFlagsEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// $23d7e handles pending flags after the earlier display tests.
// Apply local counter changes only up to the first separate service.
[[nodiscard]] inline DeuterosTurnPostQueueFlagsEon advance_deuteros_turn_post_queue_flags(
    const DeuterosTurnPostQueueCompleteEon& complete, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnPostQueueFlagsEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!complete.accepted || complete.original_execution_observed || complete.stop_before_address != 0x23d7e
        || !matches(memory, 0x23d7e, 0xaa, "3d6616a74f7254e4b819af85685c03a2faff9ffbfc3d67b74524c841ecc55a9c"))
        return reject("Deuteros post-queue flags lack their owned caller or source");
    NativeRuntimeEffectBatch effects{"deuteros-post-queue-flags-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&effects](std::uint32_t at, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto finish = [&](std::uint32_t stop) {
        if (!effects.effects.empty()) {
            const auto applied = memory.apply(effects);
            if (!applied.accepted) return reject(applied.error);
        }
        result.accepted = true; result.stop_before_address = stop;
        return result;
    };
    const auto first = read(memory, 0x1c2d2, 1);
    if (!first) return reject("Deuteros post-queue first flag is unowned");
    if (*first) return finish(0x23d86);
    const auto second = read(memory, 0x1c2d4, 1);
    if (!second) return reject("Deuteros post-queue second flag is unowned");
    if (*second) return finish(0x23d98);
    const auto third = read(memory, 0x1c354, 1);
    if (!third) return reject("Deuteros post-queue third flag is unowned");
    if (*third) {
        put(0x1c354, *third - 1U);
        if (*third == 1) return finish(0x23db2);
    }
    const auto fourth = read(memory, 0x1c378, 1);
    if (!fourth) return reject("Deuteros post-queue fourth flag is unowned");
    if (*fourth) {
        const auto phase = read(memory, 0x376c0, 1);
        if (!phase) return reject("Deuteros post-queue phase is unowned");
        const auto next = (*phase + 1U) & 0xffU;
        put(0x376c0, next);
        if (!(next & 3U)) {
            put(0x1c378, *fourth - 1U);
            if (*fourth == 1) return finish(0x23de0);
        }
    }
    const auto gate = read(memory, 0x1c372, 1);
    if (!gate) return reject("Deuteros post-queue gate is unowned");
    if (*gate == 1) { put(0x1c372, 2); return finish(0x23dfa); }
    const auto timer = read(memory, 0x1c37e, 1);
    if (!timer) return reject("Deuteros post-queue timer is unowned");
    if (*timer) {
        put(0x1c37e, *timer - 1U);
        if (*timer == 1) return finish(0x23e12);
    }
    const auto last = read(memory, 0x1c2d7, 1);
    if (!last) return reject("Deuteros post-queue last flag is unowned");
    return finish(*last ? 0x23e22U : 0x23e28U);
}

} // namespace eon
