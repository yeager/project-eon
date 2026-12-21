#pragma once

#include <cstdint>
#include <limits>
#include <optional>

namespace eon {

// Both presentation modes use the same host clock while the game owns
// focused input. This policy makes no claim about original hardware timing.
[[nodiscard]] constexpr bool standard_pc_int1c_host_enabled(
    bool active_millennium_launch, bool settings_open, bool keyboard_focused) noexcept {
    return active_millennium_launch && !settings_open && keyboard_focused;
}

// Optional Eon host policy for a standard PC BIOS timer. This is not a
// measurement of a particular game. The recipient owns interrupt state.
class StandardPcInt1cDeliveryClock final {
public:
    static constexpr std::uint64_t pit_hz = 1'193'180;
    static constexpr std::uint64_t divisor = 65'536;
    static constexpr unsigned maximum_catch_up = 8;

    void reset() noexcept {
        generation_ = 0;
        sequence_ = 0;
        suspend();
    }

    // Discard elapsed time and fractional phase while paused. Keep IDs
    // monotonic when the same generation resumes.
    void suspend() noexcept {
        last_ns_.reset();
        phase_ = 0;
        pending_ = 0;
    }

    template <class Deliver>
    void advance(std::uint64_t now_ns, std::uint64_t generation, Deliver&& deliver) {
        advance(now_ns, generation, true, deliver);
    }

    // A native call can be between safe interrupt boundaries for several
    // frames. Retain bounded pending ticks while the session remains active.
    template <class Deliver>
    void advance(std::uint64_t now_ns, std::uint64_t generation, bool ready, Deliver&& deliver) {
        if (!generation) {
            reset();
            return;
        }
        if (generation_ != generation) {
            reset();
            generation_ = generation;
            last_ns_ = now_ns;
            return;
        }
        if (!last_ns_) {
            last_ns_ = now_ns;
            return;
        }
        // A backward host timestamp cannot create elapsed time or move the
        // baseline back. A clock reset requires an explicit suspend/reset.
        if (now_ns < *last_ns_) return;
        const auto elapsed = now_ns - *last_ns_;
        last_ns_ = now_ns;

        constexpr std::uint64_t ns_per_second = 1'000'000'000;
        constexpr std::uint64_t period_units = divisor * ns_per_second;
        // Split seconds from nanoseconds before multiplying. Even the
        // largest uint64 nanosecond interval fits in these products.
        const auto cycles = (elapsed / ns_per_second) * pit_hz;
        const auto fraction = (elapsed % ns_per_second) * pit_hz;
        const auto remainder = (cycles % divisor) * ns_per_second + fraction + phase_;
        auto due = cycles / divisor + remainder / period_units;
        phase_ = remainder % period_units;
        if (due > maximum_catch_up) due = maximum_catch_up;
        const auto room = maximum_catch_up - pending_;
        pending_ += static_cast<unsigned>(due > room ? room : due);
        if (!ready) return;
        while (pending_) {
            if (sequence_ == std::numeric_limits<std::uint64_t>::max()
                || !deliver(generation_, sequence_ + 1U)) {
                // Do not queue a rejected interrupt for later replay.
                suspend();
                return;
            }
            ++sequence_;
            --pending_;
        }
    }

private:
    std::uint64_t generation_ = 0, sequence_ = 0, phase_ = 0;
    unsigned pending_ = 0;
    std::optional<std::uint64_t> last_ns_;
};

} // namespace eon
