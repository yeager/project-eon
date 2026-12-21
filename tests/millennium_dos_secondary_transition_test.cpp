#include "engine/millennium_dos_secondary_transition.hpp"

#include <cassert>

void test_millennium_dos_secondary_transition() {
    using namespace eon;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.next_instruction = 0x9f1d;
    prior.secondary_list_active = true;
    prior.map_research_panel = true;
    MillenniumDosPostGxSequenceCheckpoint start = prior;
    start.next_instruction = 0x9fcd;
    start.next_target = 0x9dd5;
    assert(is_millennium_dos_secondary_start_transition(prior, start));
    assert(!is_millennium_dos_secondary_completed_return_transition(prior, start));
    auto done = prior;
    done.secondary_list_active = false;
    done.map_research_panel = true;
    done.next_instruction = 0x7fd0;
    done.next_target = 0x0bd7;
    assert(is_millennium_dos_secondary_completed_return_transition(prior, done));
    assert(!is_millennium_dos_secondary_start_transition(prior, done));
    auto detached = prior;
    detached.next_target = 0x4bf7;
    assert(!is_millennium_dos_secondary_start_transition(detached, start));
    assert(!is_millennium_dos_secondary_completed_return_transition(detached, done));
    detached = prior;
    detached.secondary_special_active = true;
    assert(!is_millennium_dos_secondary_start_transition(detached, start));
    assert(!is_millennium_dos_secondary_completed_return_transition(detached, done));
    done.secondary_list_active = true;
    assert(!is_millennium_dos_secondary_completed_return_transition(prior, done));
    start.next_target = 0x830f;
    assert(!is_millennium_dos_secondary_start_transition(prior, start));
    start.next_target = 0x9dd5;
    start.secondary_special_active = true;
    assert(!is_millennium_dos_secondary_start_transition(prior, start));
    done.secondary_list_active = false;
    done.secondary_special_active = true;
    assert(!is_millennium_dos_secondary_completed_return_transition(prior, done));

    using C = MillenniumDosF4DrawCall;
    MillenniumDosPostGxSequenceCheckpoint stream;
    stream.secondary_list_active = true;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.remaining = 1; stream.helper_segment = 0x4000; stream.ax = 0x7c12;
    stream.f4_draw = {C::template_stream, 0x4000, 0, 0x05f7, 0x7c12, 0x9e30};
    auto next = stream;
    next.f4_draw = {C::graphics, 0x4000, 0, 0x0666, 0x00b7, 0x9e3f};
    next.ax = 0x00b7;
    assert(is_millennium_dos_secondary_stream_transition(stream, next));
    auto detached_stream = stream; detached_stream.remaining = 0;
    assert(!is_millennium_dos_secondary_stream_transition(detached_stream, next));
    auto detached_next = next; detached_next.ax = 0;
    assert(!is_millennium_dos_secondary_stream_transition(stream, detached_next));
    stream = next;
    next.f4_draw = {C::template_stream, 0x4000, 0, 0x05f7, 0x7c12, 0x9e7b};
    next.ax = 0x7c12;
    assert(is_millennium_dos_secondary_stream_transition(stream, next));
    stream.f4_draw = {C::graphics, 0x4000, 36, 0x0666, 0x1234, 0x9e7f};
    stream.ax = 0x1234; next.f4_draw.index = 37;
    assert(is_millennium_dos_secondary_stream_transition(stream, next));
    stream.f4_draw.index = 37;
    next.next_instruction = 0x9ea6; next.next_target = 0x0b76;
    next.f4_draw = {C::wait, 0x4000, 38, 0x0b76, 0, 0x9ea6};
    assert(is_millennium_dos_secondary_stream_transition(stream, next));
    stream.f4_draw = {C::graphics, 0x4000, 38, 0x0666, 0x002f, 0x9fd8};
    stream.ax = 0x002f;
    next.next_instruction = 0x9fe0; next.next_target = 0x0bdf;
    next.f4_draw = {C::complete, 0x4000, 38, 0x0bdf, 0, 0x9fe0};
    assert(is_millennium_dos_secondary_stream_transition(stream, next));
}
