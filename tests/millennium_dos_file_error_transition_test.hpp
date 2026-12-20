#pragma once

#include "engine/millennium_dos_native_process.hpp"

#include <cassert>
#include <tuple>

inline void test_millennium_dos_file_error_transition() {
    using namespace eon;
    for (const auto& [slot, entry, message] : {
             std::tuple{0x7511, 0xc652, 0x187},
             {0x7519, 0xc657, 0x188}, {0x7519, 0xc657, 0x18a}}) {
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = 0x4000;
        prior.map_navigation = true; prior.cx = slot; prior.next_instruction = entry;
        auto next = prior;
        next.next_instruction = 0xc668; next.next_target = 0; next.ax = message;
        assert(is_millennium_dos_file_error_transition(prior, next));
        auto detached = next; ++detached.generation;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        detached = next; detached.map_navigation = false;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        prior = next;
        next.next_instruction = 0xc66c; next.next_target = 0x0666;
        assert(is_millennium_dos_file_error_transition(prior, next));
        detached = next; detached.ax = 0x129;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        prior = next;
        next.next_instruction = 0xc66f; next.next_target = 0x0596;
        assert(is_millennium_dos_file_error_transition(prior, next));
        prior = next;
        next.next_instruction = 0xc672; next.next_target = 0x0b9d;
        assert(is_millennium_dos_file_error_transition(prior, next));
        prior = next;
        next.next_instruction = 0xc980; next.next_target = 0;
        assert(is_millennium_dos_file_error_transition(prior, next));
        detached = next; detached.original_execution_observed = true;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        detached = next; detached.next_target = 0x4d36;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        prior = next;
        next.next_instruction = 0xc989; next.next_target = 0x4d36; next.ax = 0x23;
        assert(is_millennium_dos_file_error_transition(prior, next));
        detached = next; detached.cx = 0x7415;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        prior = next;
        prior.next_instruction = 0xca37; prior.next_target = 0;
        prior.si = 0xc652; prior.dx = 0x0c04; prior.ax = 0x189; prior.remaining = 0;
        next = prior; next.next_instruction = 0x76e9; next.next_target = 0x0b76;
        assert(is_millennium_dos_file_error_transition(prior, next));
        detached = next; detached.si++;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
        detached = next; detached.cx = 0x7415;
        assert(!is_millennium_dos_file_error_transition(prior, detached));
    }
    for (const auto cx : {0x7415, 0x7511, 0x7519}) {
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = 0x4000; prior.map_navigation = true;
        prior.cx = cx; prior.next_instruction = 0xc9a4; prior.next_target = 0x0666; prior.ax = 0x185;
        auto next = prior;
        next.next_instruction = 0xc9a9; next.next_target = 0x06cf; next.ax = 7;
        assert(is_millennium_dos_file_panel_init_color_transition(prior, next));
        auto detached = next; detached.cx = 0x1234;
        assert(!is_millennium_dos_file_panel_init_color_transition(prior, detached));
        prior = next;
        next.next_instruction = 0xc9bb; next.next_target = 0x053a;
        next.dx = 0xc60c; next.remaining = 4;
        assert(is_millennium_dos_file_panel_init_color_transition(prior, next));
        detached = next; detached.remaining = 3;
        assert(!is_millennium_dos_file_panel_init_color_transition(prior, detached));
    }
}
