#include "engine/standard_pc_int1c_delivery_clock.hpp"

#include <cassert>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

int main() {
    using namespace eon;
    assert(standard_pc_int1c_host_enabled(true, false, true));
    assert(!standard_pc_int1c_host_enabled(false, false, true));
    assert(!standard_pc_int1c_host_enabled(true, true, true));
    assert(!standard_pc_int1c_host_enabled(true, false, false));
    StandardPcInt1cDeliveryClock clock;
    std::vector<std::pair<std::uint64_t, std::uint64_t>> ticks;
    const auto deliver = [&](auto generation, auto sequence) {
        ticks.emplace_back(generation, sequence);
        return true;
    };
    clock.advance(0, 0, deliver);
    clock.advance(0, 7, deliver);
    clock.advance(54'925'000, 7, deliver);
    assert(ticks.empty());
    clock.advance(54'926'000, 7, deliver);
    assert(ticks.size() == 1 && ticks.back() == std::make_pair(std::uint64_t{7}, std::uint64_t{1}));
    // Exactly one second contains 18 ticks with a fractional remainder.
    clock.advance(1'000'000'000, 7, deliver);
    assert(ticks.size() == 9); // bounded catch-up discards excess whole ticks
    clock.advance(1'000'000'000, 7, deliver);
    assert(ticks.size() == 9);
    clock.advance(999'000'000, 7, deliver); // backward time does not move baseline
    clock.advance(1'000'000'000, 7, deliver);
    assert(ticks.size() == 9);
    clock.suspend();
    clock.advance(5'000'000'000, 7, deliver);
    clock.advance(5'054'926'000, 7, deliver);
    assert(ticks.back().second == 10);
    unsigned rejected = 0;
    clock.advance(5'110'000'000, 7, [&](auto generation, auto sequence) {
        assert(generation == 7 && sequence == 11);
        ++rejected;
        return false;
    });
    clock.advance(8'000'000'000, 7, deliver);
    assert(rejected == 1 && ticks.back().second == 10);
    clock.advance(8'054'926'000, 7, deliver);
    assert(ticks.back().second == 11);
    clock.advance(9'000'000'000, 8, deliver);
    clock.advance(9'054'926'000, 8, deliver);
    assert(ticks.back().first == 8 && ticks.back().second == 1);
    clock.reset();
    clock.advance(0, 9, deliver);
    clock.advance(std::numeric_limits<std::uint64_t>::max(), 9, deliver);
    assert(ticks.back().first == 9 && ticks.back().second == 8);

    // Check rational phase over many short host intervals without rounding
    // each period to an integer number of nanoseconds.
    clock.reset();
    std::uint64_t count = 0;
    const auto count_tick = [&](auto generation, auto sequence) {
        assert(generation == 10 && sequence == ++count);
        return true;
    };
    for (std::uint64_t ms = 0; ms <= 60'000; ++ms)
        clock.advance(ms * 1'000'000, 10, count_tick);
    assert(count == 60 * StandardPcInt1cDeliveryClock::pit_hz / StandardPcInt1cDeliveryClock::divisor);

    // Transient native boundaries retain phase and bounded pending ticks.
    clock.reset();
    ticks.clear();
    clock.advance(0, 20, false, deliver);
    clock.advance(54'926'000, 20, false, deliver);
    clock.advance(109'851'000, 20, false, deliver);
    assert(ticks.empty());
    clock.advance(109'851'000, 20, true, deliver);
    assert(ticks.size() == 2 && ticks[0].second == 1 && ticks[1].second == 2);
    // Excess whole ticks are dropped even when readiness is delayed.
    clock.advance(20'000'000'000, 20, false, deliver);
    clock.advance(40'000'000'000, 20, false, deliver);
    assert(ticks.size() == 2);
    clock.advance(40'000'000'000, 20, true, deliver);
    assert(ticks.size() == 2 + StandardPcInt1cDeliveryClock::maximum_catch_up);
    assert(ticks.back().second == 10);
    clock.advance(40'000'000'000, 20, true, deliver);
    assert(ticks.back().second == 10);

    // A pause discards queued ticks and fractional phase but preserves IDs.
    clock.advance(41'000'000'000, 20, false, deliver);
    clock.suspend();
    clock.advance(99'000'000'000, 20, true, deliver);
    assert(ticks.back().second == 10);
    clock.advance(99'054'926'000, 20, true, deliver);
    assert(ticks.back().first == 20 && ticks.back().second == 11);

    // A new generation discards old pending ticks and starts at ID 1.
    clock.advance(100'000'000'000, 20, false, deliver);
    clock.advance(101'000'000'000, 21, true, deliver);
    assert(ticks.back().first == 20 && ticks.back().second == 11);
    clock.advance(101'054'926'000, 21, true, deliver);
    assert(ticks.back().first == 21 && ticks.back().second == 1);
}
