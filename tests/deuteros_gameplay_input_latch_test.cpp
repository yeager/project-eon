#include "deuteros_gameplay_input_latch.hpp"

#include <cassert>

int main() {
    eon::DeuterosInitialPointerSync pointer;
    int submissions = 0;
    const auto submit = [&] { return ++submissions >= 2; };
    pointer.synchronize(false, submit);
    assert(submissions == 0);
    pointer.synchronize(true, submit);
    pointer.synchronize(true, submit);
    pointer.synchronize(true, submit);
    assert(submissions == 2);
    pointer.synchronize(false, submit);
    pointer.observed();
    pointer.synchronize(true, submit);
    assert(submissions == 2);
    pointer.reset();
    pointer.synchronize(true, submit);
    assert(submissions == 3);
    // Queued mouse/touch edges retain their event-time qualifier even when
    // the host's final mouse state has already changed.
    assert(eon::deuteros_mouse_qualifier(false, false, false) == 0);
    assert(eon::deuteros_mouse_qualifier(true, false, false) == 0x4000);
    assert(eon::deuteros_mouse_qualifier(true, false, true) == 0x6000);
    assert(eon::deuteros_mouse_qualifier(false, true, true) == 0x6000);
    assert(eon::deuteros_mouse_qualifier(false, true, false) == 0x4000);
    assert(eon::deuteros_mouse_qualifier(false, false, false) == 0);
    eon::DeuterosGameplayInputLatch input;
    input.begin_frame();
    input.update(true, false);
    input.update(false, false);
    input.update(false, true);
    assert(input.fire() && !input.right());
    input.begin_frame();
    assert(!input.fire() && input.right());
    input.update(false, false);
    assert(input.right());
    input.begin_frame();
    assert(!input.fire() && !input.right());
    input.update(true, true);
    input.update(false, false);
    input.reset();
    input.begin_frame();
    assert(!input.fire() && !input.right());
}
