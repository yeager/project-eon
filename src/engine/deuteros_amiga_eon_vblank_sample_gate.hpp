#pragma once

#include <cstdint>
#include <optional>

namespace eon {

// A waiting native INTREQR read can consume one new host VBL pulse.
// The tick already visible when the wait begins belongs to the previous work.
class DeuterosAmigaEonVblankSampleGate final {
public:
    [[nodiscard]] bool sample(const std::uint64_t generation,
        const std::optional<std::uint64_t> applied_tick) noexcept {
        if (!generation) {
            reset();
            return false;
        }
        if (generation_ != generation) {
            generation_ = generation;
            last_tick_ = applied_tick;
            return false;
        }
        if (!applied_tick || (last_tick_ && *applied_tick <= *last_tick_)) return false;
        last_tick_ = applied_tick;
        return true;
    }

    void reset() noexcept {
        generation_ = 0;
        last_tick_.reset();
    }

private:
    std::uint64_t generation_ = 0;
    std::optional<std::uint64_t> last_tick_;
};

} // namespace eon
