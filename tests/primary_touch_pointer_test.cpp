#include "platform/primary_touch_pointer.hpp"

#include <cassert>
#include <limits>

int main() {
    eon::PrimaryTouchPointer pointer;
    assert(pointer.begin(0));
    assert(pointer.owns(0));
    assert(!pointer.begin(9));
    assert(!pointer.end(9));
    assert(pointer.owns(0));
    assert(pointer.end(0));
    assert(!pointer.end(0));
    assert(pointer.begin(9));
    pointer.clear();
    assert(!pointer.owns(9));
    assert(pointer.begin(12));
    const auto point = eon::touch_window_point(0.25F, 0.5F, 800, 600);
    assert(point && point->x == 200 && point->y == 300);
    assert(!eon::touch_window_point(-0.1F, 0, 800, 600));
    assert(!eon::touch_window_point(0, 1.1F, 800, 600));
    assert(!eon::touch_window_point(0, 0, 0, 600));
    assert(!eon::touch_window_point(std::numeric_limits<float>::quiet_NaN(), 0, 800, 600));
}
