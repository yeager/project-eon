#include "millennium_input_latch.hpp"

#include <cassert>
#include <utility>
#include <vector>

int main() {
    static_assert(eon::millennium_owns_f1(true, true));
    static_assert(!eon::millennium_owns_f1(false, true));
    static_assert(!eon::millennium_owns_f1(true, false));
    static_assert(!eon::renderer_handles_f10(true, true, false, false));
    static_assert(eon::renderer_handles_f10(true, true, false, true));
    static_assert(eon::renderer_handles_f10(true, true, true, false));
    static_assert(eon::renderer_handles_f10(false, true, false, false));
    static_assert(eon::renderer_handles_f10(true, false, false, false));
    static_assert(!eon::renderer_handles_escape(true, false));
    static_assert(eon::renderer_handles_escape(true, true));
    static_assert(eon::renderer_handles_escape(false, false));
    static_assert(eon::renderer_handles_escape(false, true));
    eon::MillenniumPrimaryButtonSources sources;
    assert(sources.touch(true) == true);
    assert(!sources.mouse(true).has_value());
    assert(!sources.touch(false).has_value());
    assert(sources.mouse(false) == false);
    assert(sources.mouse(true) == true);
    assert(!sources.touch(true).has_value());
    assert(!sources.mouse(false).has_value());
    assert(sources.touch(false) == false);
    assert(sources.touch(true) == true);
    sources.reset();
    assert(!sources.touch(false).has_value());

    eon::MillenniumInputLatch latch;
    std::vector<std::pair<unsigned, bool>> delivered;
    const auto deliver = [&](const eon::MillenniumInputLatch::Edge e) {
        delivered.emplace_back(e.code, e.down);
        return true;
    };
    latch.begin_frame(deliver);
    assert(latch.submit({0x1e, true}, deliver));
    assert(latch.submit({0x1e, false}, deliver));
    assert(latch.submit({0x30, true}, deliver));
    assert(delivered.size() == 1 && latch.pending() == 2);
    latch.begin_frame(deliver);
    assert((delivered == std::vector<std::pair<unsigned, bool>>{
        {0x1e, true}, {0x1e, false}, {0x30, true}}));
    assert(latch.submit({0x30, false}, deliver));
    assert(latch.pending() == 1);
    latch.reset();
    latch.begin_frame(deliver);
    assert(delivered.size() == 3 && !latch.pending());
    assert(!latch.submit({0x80, true}, deliver));
    assert(!latch.submit({1, true}, [](auto) { return false; }));
    assert(latch.submit({1, true}, deliver));
    for (std::size_t i = 0; i < latch.capacity; ++i)
        assert(latch.submit({1, false}, deliver));
    assert(!latch.submit({1, false}, deliver));
    latch.reset();
    assert(!latch.pending());
    // The host releases delivered controls and resets the queue on overflow.
    bool held = false;
    const auto host = [&](const eon::MillenniumInputLatch::Edge e) {
        held = e.down;
        return true;
    };
    latch.begin_frame(host);
    assert(latch.submit({2, true}, host) && held);
    for (std::size_t i = 0; i < latch.capacity; ++i)
        assert(latch.submit({2, false}, host));
    if (!latch.submit({2, false}, host)) {
        held = false;
        latch.reset();
    }
    latch.begin_frame(host);
    assert(!held && !latch.pending());
    latch.begin_frame(deliver);
    std::vector<eon::MillenniumInputLatch::Edge> positions;
    const auto position_host = [&](const eon::MillenniumInputLatch::Edge edge) {
        positions.push_back(edge);
        return true;
    };
    assert(latch.submit({0, true, 120, 45, true}, position_host));
    assert(latch.submit({0, false, 130, 50, true}, position_host));
    latch.begin_frame(position_host);
    assert(positions.size() == 2 && positions[0].down && !positions[1].down
        && positions[0].positioned && positions[0].x == 120 && positions[1].x == 130);
}
