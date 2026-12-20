#pragma once

#include <cstdint>
#include <limits>
#include <optional>

namespace eon {

// Host scheduling policy for the admitted EGA title wait. Ticks represent
// Eon's 50 Hz display clock and carry no original hardware observation.
class MillenniumDosTitleEgaRetraceClock final {
public:
    static constexpr std::uint64_t period_ns = 1'000'000'000ULL / 50;
    static constexpr unsigned maximum_catch_up = 8;

    void reset() noexcept {
        generation_.reset();
        last_ns_.reset();
        accumulator_ns_ = tick_ = 0;
    }

    // The title may leave and re-enter its wait within one generation.
    // Preserve the host tick sequence while discarding elapsed wait time.
    void suspend() noexcept {
        last_ns_.reset();
        accumulator_ns_ = 0;
    }

    template <class Deliver>
    void advance(const std::uint64_t now_ns, const std::uint64_t generation, Deliver&& deliver) {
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
        const auto elapsed = now_ns >= *last_ns_ ? now_ns - *last_ns_ : 0;
        last_ns_ = now_ns;
        accumulator_ns_ = elapsed > std::numeric_limits<std::uint64_t>::max() - accumulator_ns_
            ? std::numeric_limits<std::uint64_t>::max() : accumulator_ns_ + elapsed;
        unsigned delivered = 0;
        while (accumulator_ns_ >= period_ns && delivered < maximum_catch_up) {
            if (tick_ == std::numeric_limits<std::uint64_t>::max() || !deliver(tick_ + 1U)) {
                accumulator_ns_ = 0;
                return;
            }
            ++tick_;
            ++delivered;
            accumulator_ns_ -= period_ns;
        }
        // Bound work after a suspended window while retaining the phase.
        if (delivered == maximum_catch_up) accumulator_ns_ %= period_ns;
    }

private:
    std::optional<std::uint64_t> generation_;
    std::optional<std::uint64_t> last_ns_;
    std::uint64_t accumulator_ns_ = 0, tick_ = 0;
};

} // namespace eon
