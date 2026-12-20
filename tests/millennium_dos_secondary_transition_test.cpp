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
}
