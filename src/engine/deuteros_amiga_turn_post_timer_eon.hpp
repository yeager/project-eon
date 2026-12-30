#pragma once

#include "engine/deuteros_amiga_turn_post_status_eon.hpp"

namespace eon {

struct DeuterosPostTimerEon {
    bool accepted = false;
    std::string error;
    std::uint32_t stop_before_address = 0, index = 0;
};

// $38e18 handles signed timers by decrementing the low byte. The
// nonzero result prints the indexed value before returning to the scan.
// Keep display and expiry calls separate until their receipts are available.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_active(
    const DeuterosPostTimerEon& timer, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!timer.accepted || timer.stop_before_address != 0x38e18 || timer.index >= 9
        || !matches(memory, 0x38e18, 0x30, "c4cd1dfc5ceb13e54e025d5c67538f4cca9ea58b5aad62c5eb90d29be20e3860")) {
        out.error = "Post-status active timer lacks its owned source";
        return out;
    }
    const auto at = 0x1c282U + timer.index * 2U;
    const auto value = read(memory, at, 2);
    if (!value || !(*value & 0x8000U)) {
        out.error = "Post-status active timer requires its owned signed value";
        return out;
    }
    if ((*value & 0xffU) == 1) {
        out.index = timer.index; out.stop_before_address = 0x38e4a; out.accepted = true;
        return out;
    }
    const auto applied = memory.apply({"deuteros-post-active-timer-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, (*value & 0xff00U) | ((*value - 1U) & 0xffU)}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.index = timer.index; out.stop_before_address = 0x38e20; out.accepted = true;
    return out;
}

// $38e4a clears a signed timer before testing the same ship mapping as
// $38d16. Only the no-ship branch returns without further service calls.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_active_empty_expiry(
    const DeuterosPostTimerEon& timer, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!timer.accepted || timer.stop_before_address != 0x38e4a || timer.index >= 9
        || !matches(memory, 0x38e4a, 0x24, "8aaf2ec906aa62a100a8425816173494fe5a52080c0ea4f989359ca8bd1fc4e8")) {
        out.error = "Post-status active expiry lacks its owned source";
        return out;
    }
    const auto at = 0x1c282U + timer.index * 2U;
    const auto value = read(memory, at, 2);
    const auto mapping = read(memory, 0x1c270U + timer.index * 2U, 2);
    if (!value || !(*value & 0x8000U) || (*value & 0xffU) != 1
        || !mapping || *mapping >= 160 || read(memory, 0x1965aU + *mapping, 1) != 0) {
        out.error = "Post-status active expiry requires its owned empty ship mapping";
        return out;
    }
    const auto applied = memory.apply({"deuteros-post-active-expiry-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.index = timer.index; out.stop_before_address = 0x38e16; out.accepted = true;
    return out;
}

// Expiry with no associated ship takes $38e16 directly to RTS.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_empty_expiry(
    const DeuterosPostTimerEon& timer, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    const auto mapping = read(memory, 0x1c270U + timer.index * 2U, 2);
    if (!timer.accepted || timer.stop_before_address != 0x38d16 || timer.index >= 9
        || !mapping || *mapping >= 160
        || read(memory, 0x1c282U + timer.index * 2U, 2) != 1
        || read(memory, 0x1965aU + *mapping, 1) != 0
        || !matches(memory, 0x38d16, 0x102, "5fd04ccd36a372065298f03f0ad04d70a4c76efbfa3f90c737dbca874338ff45")) {
        out.error = "Post-status expiry requires its owned empty ship mapping";
        return out;
    }
    const auto applied = memory.apply({"deuteros-post-empty-expiry-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c282U + timer.index * 2U},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.index = timer.index; out.stop_before_address = 0x38e16; out.accepted = true;
    return out;
}

// $38cc8 scans the nine timers, skipping the selected byte after index zero.
// $38d00 decrements ordinary timers and calls $38d16 at expiry.
template<class Caller>
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer(
    const Caller& previous, NativeRuntimeMemory& memory, unsigned start_index = 0) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!previous.accepted || previous.original_execution_observed || previous.stop_before_address != 0x38cc8
        || !matches(memory, 0x38cc8, 0x38, "cda7318322898951e093f5ddc5a5dd93872157fe88765a04839fdfef3e8bb50a")
        || !matches(memory, 0x38d00, 0x16, "9b99773b5617214592b4cc79145c50036ab067928ea9a5fcb21e48bb15f42ad8"))
        return fail("Post-status timer lacks its owned caller or source");
    const auto skip = read(memory, 0x1c38f, 1);
    if (!skip || *skip >= 9 || start_index > 9) return fail("Post-status timer skip is unowned");
    auto next = memory;
    const auto index_write = [&](std::uint32_t index) {
        return next.apply({"deuteros-post-timer-index-" + std::to_string(next.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x38cb8}, W::word,
                NativeRuntimeByteOrder::big_endian, index}}}).accepted;
    };
    for (unsigned i = start_index; i < 9; ++i) {
        if (i && i == *skip) continue;
        const auto timer = read(next, 0x1c282U + i * 2U, 2);
        if (!timer) return fail("Post-status timer is unowned");
        if (*timer & 0x8000U || *timer == 1) {
            if (!index_write(i)) return fail("Post-status timer index failed");
            out.index = i;
            out.stop_before_address = (*timer & 0x8000U) ? 0x38e18U : 0x38d16U;
            out.accepted = true;
            memory = std::move(next);
            return out;
        }
        if (*timer) {
            const auto result = next.apply({"deuteros-post-timer-" + std::to_string(next.revision()), true,
                {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c282U + i * 2U}, W::word,
                    NativeRuntimeByteOrder::big_endian, *timer - 1U}}});
            if (!result.accepted) return fail(result.error);
        }
    }
    if (start_index < 9 && !index_write(*skip == 8 ? 7 : 8))
        return fail("Post-status timer index failed");
    out.index = 9; out.stop_before_address = 0x38cfe; out.accepted = true;
    memory = std::move(next);
    return out;
}

// $38cea restores the saved index before $38cee advances it. The empty
// expiry service returns at $38e16, so earlier timers must not be revisited.
[[nodiscard]] inline DeuterosPostTimerEon resume_deuteros_post_timer_empty_expiry(
    const DeuterosPostTimerEon& returned, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!returned.accepted || returned.stop_before_address != 0x38e16 || returned.index >= 9
        || read(memory, 0x38cb8, 2) != returned.index
        || read(memory, 0x1c282U + returned.index * 2U, 2) != 0) {
        out.error = "Post-status timer return lacks its owned index";
        return out;
    }
    struct Caller {
        bool accepted = true, original_execution_observed = false;
        std::uint32_t stop_before_address = 0x38cc8;
    };
    return advance_deuteros_post_timer(Caller{}, memory, returned.index + 1U);
}
} // namespace eon
