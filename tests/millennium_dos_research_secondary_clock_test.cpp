#include "engine/millennium_dos_research_secondary_clock.hpp"
#include "engine/millennium_dos_research_kind_two.hpp"
#include "engine/millennium_dos_research_kind_two_return.hpp"
#include "engine/millennium_dos_research_secondary_selection.hpp"
#include "engine/millennium_dos_research_secondary_cancel.hpp"
#include "engine/millennium_dos_research_secondary_list.hpp"
#include "engine/millennium_dos_research_secondary_input_dispatch.hpp"
#include "engine/millennium_dos_secondary_list_input.hpp"

#include <cassert>
#include <stdexcept>

void test_millennium_dos_research_secondary_clock(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, project = 0x39;
    constexpr unsigned record = 0x281bU + project;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-secondary-clock-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x8846U, 0x7fU}, {0x86b6U, 0x11U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x1300, 0); put(0x1301, 0); put(0x1302, project); put(0x1303, 0);
    put(0x12dc, 7); put(0x12dd, 0);
    put(0x86b4, 1); put(0x86b5, 0); put(0xda22, 0xcc); put(0xda23, 0x12);
    put(record + 6U, 40); put(record + 0x18U, 200); put(record + 0x19U, 100);
    assert(memory.apply(setup).accepted);
    const auto step = advance_millennium_dos_research_secondary_clock(game, memory, 1, cs);
    assert(step.accepted && step.project == project && step.next_instruction == 0x86e2);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, record + 6U) == 41);
    assert(memory.read_dos_owned_byte(cs, record + 0x19U) == 44);
    assert(memory.read_dos_owned_byte(cs, 0x1306) == 41);
    // $86b6 returns the carry of the rate/fraction sum in AL. $888a
    // increments progress once, while $88a5 handles the 99-to-100 carry.
    for (const unsigned progress : {0U, 1U, 98U, 99U, 100U}) {
        for (const unsigned rate : {0U, 1U, 127U, 128U, 254U, 255U}) {
            for (const unsigned fraction : {0U, 1U, 127U, 128U, 254U, 255U}) {
                auto trial = memory;
                setup = {"test-research-secondary-boundary", true, {}};
                put(record + 6U, static_cast<std::uint8_t>(progress));
                put(record + 0x18U, static_cast<std::uint8_t>(rate));
                put(record + 0x19U, static_cast<std::uint8_t>(fraction));
                assert(trial.apply(setup).accepted);
                const auto before = trial.checksum();
                const auto next = advance_millennium_dos_research_secondary_clock(game, trial, 1, cs);
                const unsigned sum = rate + fraction;
                if (sum > 255U && progress == 99U) {
                    assert(!next.accepted && trial.checksum() == before);
                    continue;
                }
                assert(next.accepted && trial.apply(next.effects).accepted);
                assert(trial.read_dos_owned_byte(cs, record + 0x19U) == (sum & 255U));
                const bool increment = sum > 255U && progress < 100U;
                assert(trial.read_dos_owned_byte(cs, record + 6U) == progress + (increment ? 1U : 0U));
                assert(trial.read_dos_owned_byte(cs, 0x1306) == (increment ? progress + 1U : 41U));
            }
        }
    }
    setup = {"test-research-secondary-blocked", true, {}};
    put(0x1300, 1); put(0x1301, 0);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_secondary_clock(game, memory, 1, cs).accepted);
    // $885a–$8867 returns without touching the event while its mode is
    // below three. $8875 suspends it when fewer than seven workers remain.
    {
        auto suspended = memory;
        const auto skipped = finish_millennium_dos_research_empty_second(game, suspended, 1, cs);
        assert(skipped.accepted && skipped.effects.effects.empty());
        setup = {"test-research-secondary-workers", true, {}};
        put(0x1301, 3); put(0x12dc, 6);
        assert(suspended.apply(setup).accepted);
        const auto stopped = finish_millennium_dos_research_empty_second(game, suspended, 1, cs);
        assert(stopped.accepted && suspended.apply(stopped.effects).accepted);
        assert(suspended.read_dos_owned_byte(cs, 0x1300) == 1);
        assert(suspended.read_dos_owned_byte(cs, 0x1301) == 7);
        setup = {"test-research-secondary-ready", true, {}};
        put(0x1301, 3); put(0x12dc, 7);
        assert(suspended.apply(setup).accepted);
        assert(!finish_millennium_dos_research_empty_second(game, suspended, 1, cs).accepted);
        setup = {"test-research-secondary-invalid-project", true, {}};
        put(0x1302, 2);
        assert(suspended.apply(setup).accepted);
        assert(!finish_millennium_dos_research_empty_second(game, suspended, 1, cs).accepted);
    }
    setup = {"test-research-secondary-mode-three", true, {}};
    put(0x1301, 3);
    assert(memory.apply(setup).accepted);
    assert(advance_millennium_dos_research_secondary_clock(game, memory, 1, cs).accepted);
    setup = {"test-research-secondary-clock-completion", true, {}};
    put(record + 6U, 99); put(record + 0x19U, 100);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_secondary_clock(game, memory, 1, cs).accepted);
    setup = {"test-research-secondary-clock-inactive", true, {}};
    put(0x1300, 0);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_secondary_clock(game, memory, 1, cs).accepted);

    // Controlled second-event carry through $897c and the common type-bit
    // update. The original source and dispatch table must both be owned.
    {
        auto kind_two = memory;
        setup = {"test-research-kind-two-source", true, {}};
        for (const auto& [start, count] : {std::pair{0x88a5U, 0x77U}, {0x891cU, 0x0cU}, {0x897cU, 0x13U}})
            for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
        put(0x1300, 0); put(0x1301, 0); put(record, 2);
        put(record + 6U, 99); put(record + 0x18U, 200); put(record + 0x19U, 100);
        put(0x12ee, 99); put(0x12ef, 0);
        for (unsigned i = 0; i < 24; ++i) put(0xdb19U + i, i == 0 ? 0x80 : i == 1 ? 3 : 0);
        assert(kind_two.apply(setup).accepted);
        const auto carry = plan_millennium_dos_research_kind_two(game, kind_two, 1, cs);
        assert(carry.accepted && carry.project == project && carry.next_instruction == 0x890b
            && carry.next_target == 0xbcf4);
        auto completed = kind_two;
        assert(completed.apply(carry.effects).accepted);
        assert(completed.read_dos_owned_byte(cs, record + 6U) == 100);
        assert(completed.read_dos_owned_byte(cs, record + 0x19U) == 44);
        assert(completed.read_dos_owned_byte(cs, 0x1306) == 100);
        assert(completed.read_dos_owned_byte(cs, 0x12ee) == 100);
        assert(completed.read_dos_owned_byte(cs, 0xdb19) == 0x84);
        assert(completed.read_dos_owned_byte(cs, 0xda29) == 4);
        setup = {"test-research-kind-two-saturated", true, {}};
        put(0x12ee, 100);
        assert(kind_two.apply(setup).accepted);
        assert(!plan_millennium_dos_research_kind_two(game, kind_two, 1, cs).accepted);
        const auto saturated = finish_millennium_dos_research_kind_two_saturated(game, kind_two, 1, cs);
        assert(saturated.accepted && saturated.next_instruction == 0x86e2 && !saturated.next_target);
        auto stopped = kind_two;
        assert(stopped.apply(saturated.effects).accepted);
        assert(stopped.read_dos_owned_byte(cs, record + 6U) == 99);
        assert(stopped.read_dos_owned_byte(cs, record + 0x19U) == 44);
        assert(stopped.read_dos_owned_byte(cs, 0x1306) == 99);
        assert(stopped.read_dos_owned_byte(cs, 0x1300) == 6);
        assert(stopped.read_dos_owned_byte(cs, 0x1301) == 6);
        assert(stopped.read_dos_owned_byte(cs, 0xdb19) == 0x80);
        assert(stopped.read_dos_owned_byte(cs, 0x12ee) == 100);
        setup = {"test-research-kind-two-no-carry", true, {}};
        put(0x12ee, 99); put(record + 0x19U, 0);
        assert(kind_two.apply(setup).accepted);
        assert(!plan_millennium_dos_research_kind_two(game, kind_two, 1, cs).accepted);
        assert(!finish_millennium_dos_research_kind_two_saturated(game, kind_two, 1, cs).accepted);
    }

    setup = {"test-research-secondary-dispatch-source", true, {}};
    for (const auto& [start, count] : {std::pair{0xbcadU, 4U}, {0xbcc5U, 0x2fU},
             {0xbcf4U, 0x38U}, {0xbd2cU, 0x31U}, {0xbd5dU, 0x18U},
             {0x890bU, 4U}, {0x8636U, 0x7eU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    word(0x1302, project); put(0x1306, 100); word(0xda22, 0x12cc);
    word(record + 2U, 0x46);
    // The sound table is in its own admitted segment.
    word(0x0116, 0x6000);
    setup.effects.push_back({setup.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 0x8c}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0x1234});
    for (unsigned i = 0; i < 0x2a; ++i) put(0xda6fU + i, 0);
    put(0xdad7, 0); put(0xda41, 0); put(0x12e5, 0); word(0x12e2, 0x100);
    put(0x12f7, 1); word(0x12f4, 0x1000); word(0x7bfc, 0x1234);
    assert(memory.apply(setup).accepted);
    MillenniumDosResearchCompletion output;
    output.accepted = true; output.generation = 1; output.segment = cs; output.project = project;
    output.next_instruction = 0x890b; output.next_target = 0xbcf4;
    const auto sound = return_millennium_dos_research_completion_sound(game, memory, output);
    assert(sound.accepted && memory.apply(sound.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda4a) == 0x51);
    assert(!finish_millennium_dos_research_secondary_dispatch(game, memory, output, {}).accepted);
    const auto dispatched = finish_millennium_dos_research_secondary_dispatch(game, memory, output, sound.returned);
    assert(dispatched.accepted && memory.apply(dispatched.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x12de) == 0x34);
    assert(memory.read_dos_owned_byte(cs, 0x12df) == 0x12);
    assert(memory.read_dos_owned_byte(cs, 0x12e0) == 7);
    assert(memory.read_dos_owned_byte(cs, 0x12e1) == 0x10);

    // Kind two can complete without allocating an object. $b290 then
    // returns at $b2b3 instead of entering the object scan.
    {
        auto empty_pool = memory;
        setup = {"test-kind-two-empty-return", true, {}};
        for (const auto& [start, count] : {std::pair{0x7b75U, 10U}, {0x6bc2U, 8U},
                 {0x86b6U, 0x11U}, {0x86d0U, 0x104U}, {0x87d4U, 0x49U},
                 {0x8846U, 0x5fU}, {0xb290U, 0x24U}})
            for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
        put(record, 2); put(record + 6U, 100); put(0x1306, 100);
        word(0x12ee, 1); put(0xdb19, 4); word(0xda27, 0);
        for (unsigned i = 0; i < 4; ++i) put(0x93bbU + i, 0);
        word(0xda20, 0x12cc); word(0x27c4, 0x12cc); word(0x12fa, 0);
        put(0xda09, 0); put(0xda26, 1); put(0xdb44, 0);
        word(0x12d8, 0); put(0x12da, 0); word(0x12dc, 7); put(0x12f7, 0);
        assert(empty_pool.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
        prior.status_update_dispatch = prior.status_update_selector_one = true;
        prior.research_timer_phase = 5; prior.research_timer_project = project;
        prior.research_timer_saved_da20 = 0x4567; prior.si = record;
        prior.next_instruction = 0x890b; prior.next_target = 0xbcf4;
        const auto before = empty_pool.checksum();
        const auto returned = finish_millennium_dos_research_kind_two_return(game, empty_pool, prior);
        if (!returned.accepted) throw std::runtime_error(returned.error);
        assert(returned.accepted && returned.memory && returned.checkpoint.next_instruction == 0x7be2
            && !returned.checkpoint.research_timer_phase && !returned.checkpoint.research_timer_project);
        assert(returned.memory->read_dos_owned_byte(cs, 0xda20) == 0x67);
        assert(returned.memory->read_dos_owned_byte(cs, 0xb28e) == 0);
        assert(returned.memory->read_dos_owned_byte(cs, 0xb28f) == 1);
        assert(empty_pool.checksum() == before);
        auto detached = prior; ++detached.si;
        assert(!finish_millennium_dos_research_kind_two_return(game, empty_pool, detached).accepted);
    }

    // Controlled completed record at the original translated list index.
    // This verifies the second-slot producer, without claiming a live click.
    NativeRuntimeMemory selection_memory;
    setup = {"test-research-secondary-selection-source", true, {}};
    for (unsigned i = 0; i < 0x14; ++i) put(0x9f03U + i, game[0x9e03U + i]);
    put(0x07d9, 1); put(0x07f9, 0); put(0xda1e, 2);
    for (const auto& [start, count] : {std::pair{0x9f17U, 0xb6U}, {0x9cb8U, 0x17U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    constexpr unsigned selected_record = 0x281cU + 4U * 0x1cU;
    word(0xda20, 0x12cc); word(0x9726, 1); word(0x972a, 0x9a22);
    word(0x972c, 0x9a22); word(0x972e, 5);
    put(0x9a22, 5);
    put(selected_record, 5); put(selected_record + 6U, 0); put(selected_record + 7U, 100);
    word(selected_record + 0x1aU, 0x200);
    assert(selection_memory.apply(setup).accepted);
    // $9e1b/$9e22 change these adjacent layout bytes while drawing.
    // Selection only indexes the 23-byte translation table.
    {
        auto layout = selection_memory;
        setup = {"test-research-secondary-mutable-layout", true, {}};
        put(0x9ccf, 8); put(0x9cd0, 21);
        assert(layout.apply(setup).accepted);
        assert(select_millennium_dos_secondary_event(game, layout, 1, cs, 0x4bf7, 0x9f1d).accepted);
        setup = {"test-research-secondary-invalid-kind", true, {}};
        put(0x9a22, 23);
        assert(layout.apply(setup).accepted);
        assert(!select_millennium_dos_secondary_event(game, layout, 1, cs, 0x4bf7, 0x9f1d).accepted);
    }
    const auto left = dispatch_millennium_dos_secondary_buttons(
        game, selection_memory, 1, cs, 0x9f03, MillenniumDosMouseState{0, 0, 1});
    const auto right = dispatch_millennium_dos_secondary_buttons(
        game, selection_memory, 1, cs, 0x9f03, MillenniumDosMouseState{0, 0, 2});
    const auto idle = dispatch_millennium_dos_secondary_buttons(
        game, selection_memory, 1, cs, 0x9f03, MillenniumDosMouseState{0, 0, 0});
    assert(left.accepted && left.target == 0x9ebc && left.return_instruction == 0x9f1a);
    assert(right.accepted && right.return_instruction == 0x9fee && !right.effects.effects.empty());
    assert(idle.accepted && idle.return_instruction == 0xa0d6 && !idle.target);
    assert(!dispatch_millennium_dos_secondary_buttons(game, selection_memory, 1, cs, 0x9f17,
        MillenniumDosMouseState{0, 0, 1}).accepted);
    const auto selected = select_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9f1d);
    assert(selected.accepted && selected.project == 0x71 && selected.next_instruction == 0x9fc2);
    assert(selection_memory.apply(selected.effects).accepted);
    assert(selection_memory.read_dos_owned_byte(cs, 0x1300) == 0);
    assert(selection_memory.read_dos_owned_byte(cs, 0x1302) == 0x71);
    assert(selection_memory.read_dos_owned_byte(cs, 0x1306) == 0);
    assert(selection_memory.read_dos_owned_byte(cs, 0x1309) == 2);
    // The completed-list builder admits progress 100. $9f4d resets it
    // before the kind-one branch jumps to the shared panel at $7fcd.
    {
        auto completed_memory = selection_memory;
        setup = {"test-research-completed-kind-one", true, {}};
        constexpr unsigned record = 0x281cU + 0x1cU;
        put(0x9a22, 1); put(record, 1); put(record + 6U, 100); put(record + 7U, 100);
        word(record + 0x1aU, 0x234);
        assert(completed_memory.apply(setup).accepted);
        const auto completed = select_millennium_dos_secondary_event(game, completed_memory, 1, cs, 0x4bf7, 0x9f1d);
        assert(completed.accepted && completed.project == 0x1d && completed.next_instruction == 0x7fcd);
        assert(completed_memory.apply(completed.effects).accepted);
        assert(completed_memory.read_dos_owned_byte(cs, record + 6U) == 0);
        assert(completed_memory.read_dos_owned_byte(cs, 0x1302) == 0x1d);
        assert(completed_memory.read_dos_owned_byte(cs, 0x1306) == 0);
        setup = {"test-research-completed-kind-one-progress", true, {}};
        put(record + 6U, 37);
        assert(completed_memory.apply(setup).accepted);
        const auto progressing = select_millennium_dos_secondary_event(game, completed_memory, 1, cs, 0x4bf7, 0x9f1d);
        assert(progressing.accepted && progressing.next_instruction == 0x7fcd);
        assert(completed_memory.apply(progressing.effects).accepted);
        assert(completed_memory.read_dos_owned_byte(cs, 0x1306) == 37);
    }
    assert(!select_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9f1a).accepted);
    setup = {"test-research-secondary-detached-list-pointer", true, {}};
    word(0x972c, selected_record);
    assert(selection_memory.apply(setup).accepted);
    assert(!select_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9f1d).accepted);
    setup = {"test-research-secondary-uncompleted", true, {}};
    word(0x972c, 0x9a22);
    put(selected_record + 7U, 99);
    assert(selection_memory.apply(setup).accepted);
    assert(!select_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9f1d).accepted);
    setup = {"test-research-secondary-cancel-return", true, {}};
    for (const auto& [start, count] : {std::pair{0x9feeU, 0x0bU}, {0xa06cU, 0x17U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda1e, 0); put(0x07d8, 0); word(0x9726, 0);
    word(0x1300, 0xffff); word(0x1302, 0xffff); put(0x1306, 0xff); word(0x1308, 0xffff);
    assert(selection_memory.apply(setup).accepted);
    const auto cancel = cancel_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9ff1);
    assert(cancel.accepted && cancel.next_instruction == 0x7fcd && cancel.next_target == 0x0bd7);
    assert(selection_memory.apply(cancel.effects).accepted);
    for (const unsigned at : {0x1300U, 0x1301U, 0x1302U, 0x1303U, 0x1306U, 0x1308U, 0x1309U})
        assert(selection_memory.read_dos_owned_byte(cs, at) == 0);
    assert(!cancel_millennium_dos_secondary_event(game, selection_memory, 1, cs, 0x4bf7, 0x9f1d).accepted);
    NativeRuntimeMemory list_memory;
    setup = {"test-secondary-list-source", true, {}};
    for (const auto& [start, count] : {std::pair{0x9dd5U, 0x5bU}, {0x9e30U, 0x77U}, {0x9fcdU, 0x13U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    word(0x2814, 0x2aa6); word(0x2816, 38);
    word(0x0116, 0x6000);
    setup.effects.push_back({setup.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 0x16e}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0x100});
    setup.effects.push_back({setup.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 0x100}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0});
    for (unsigned i = 0; i < 6; ++i) word(0x97aa + 2U * i, std::array<unsigned, 6>{8, 8, 10, 13, 13, 0x705}[i]);
    put(0xda13, 6); put(0xda1e, 0); put(0x07d8, 0); put(0x7c12, 0);
    for (unsigned i = 0; i < 7; ++i) put(0x9730 + i, static_cast<std::uint8_t>(i));
    for (unsigned i = 0; i < 38; ++i) {
        word(0x2aa8 + i * 0x1c, 0x100 + i);
        put(0x2aad + i * 0x1c, static_cast<std::uint8_t>(i));
    }
    assert(list_memory.apply(setup).accepted);
    auto list = begin_millennium_dos_secondary_list(game, list_memory, 1, cs, 0x9fcd, 0x9dd5);
    assert(list.accepted && list_memory.apply(list.effects).accepted);
    MillenniumDosPostGxSequenceCheckpoint scheduled;
    scheduled.generation = 1; scheduled.game_segment = cs; scheduled.secondary_list_active = true;
    NativeRuntimeEffectBatch scheduled_effects{"test-secondary-list-schedule", true, {}};
    assert(schedule_millennium_dos_secondary_list(scheduled, list.cursor, list_memory, scheduled_effects));
    assert(scheduled.next_instruction == 0x067b && scheduled.next_target == 0x05f7
        && scheduled.helper_segment == cs && scheduled.helper_offset == 0x7c12);
    scheduled.eon_owned = false;
    assert(!resume_millennium_dos_secondary_list_stream(game, scheduled, list_memory).accepted);
    scheduled.eon_owned = true;
    const auto resumed = resume_millennium_dos_secondary_list_stream(game, scheduled, list_memory);
    assert(resumed.accepted && resumed.checkpoint.f4_draw.return_instruction == 0x9e3f);
    auto detached = scheduled;
    detached.remaining = 0;
    assert(!resume_millennium_dos_secondary_list_stream(game, detached, list_memory).accepted);
    detached = scheduled; detached.next_target = 0x0666;
    assert(!resume_millennium_dos_secondary_list_stream(game, detached, list_memory).accepted);
    unsigned rows = 0;
    for (unsigned step = 0; step < 100 && list.cursor.call != MillenniumDosF4DrawCall::complete; ++step) {
        const auto cursor = list.cursor;
        if (cursor.return_instruction == 0x9e7f) ++rows;
        list = advance_millennium_dos_secondary_list(game, list_memory, cursor, cursor.target, cursor.return_instruction);
        assert(list.accepted);
        if (!list.effects.effects.empty()) assert(list_memory.apply(list.effects).accepted);
    }
    assert(rows == 38 && list.cursor.call == MillenniumDosF4DrawCall::complete
        && list.cursor.target == 0x0bdf && list.cursor.return_instruction == 0x9fe0);
    assert(list_memory.read_dos_owned_byte(cs, 0xda1e) == 0x0a);
    assert(list_memory.read_dos_owned_byte(cs, 0x75aa) == 0);

    setup = {"test-secondary-list-input-source", true, {}};
    for (const auto& [start, count] : {std::pair{0x9fe1U, 0x0dU}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U},
             {0x9ea3U, 4U}, {0x0b76U, 0x19U},
             {0x7601U, 0x0fU}, {0xa0d6U, 0x6eU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    word(0x75c3, 0x9fe1); put(0xda13, 6); put(0xda1e, 10);
    put(0x07d9, 1); put(0x07f9, 0);
    word(0x07e2, 0); word(0x07e4, 639); word(0x07e6, 0); word(0x07e8, 199);
    word(0x07da, 8 * 4); word(0x07dc, 8 * 8);
    word(0x9726, 0); word(0x972a, 0x2aa6); word(0x972e, 38);
    for (unsigned i = 0; i < 5; ++i) word(0x9758 + 2 * i, std::array<unsigned, 5>{8, 8, 10, 13, 13}[i]);
    word(0x2aa8, 123);
    assert(list_memory.apply(setup).accepted);
    scheduled = {};
    scheduled.generation = 1; scheduled.game_segment = cs; scheduled.eon_owned = true;
    scheduled.secondary_list_active = true; scheduled.next_instruction = 0x760f;
    scheduled.next_target = scheduled.ax = 0x9fe1;
    auto input = dispatch_millennium_dos_secondary_list_input(game, scheduled, list_memory,
        MillenniumDosMouseState{64, 64, 0});
    assert(input.accepted && input.checkpoint.next_instruction == 0xa0d6);
    input = dispatch_millennium_dos_secondary_list_input(game, scheduled, list_memory,
        MillenniumDosMouseState{64, 64, 1});
    assert(input.accepted && input.checkpoint.next_instruction == 0x9fee && input.checkpoint.next_target == 0x9ebc);
    auto key_memory = list_memory;
    setup = {"test-secondary-list-keyboard", true, {}};
    put(0x07f9, 1); word(0x09f0, 1);
    word(0x07de, 64); word(0x07e0, 64);
    put(0x2f23, 0); put(0x2f36, 0);
    assert(key_memory.apply(setup).accepted);
    auto key_input = dispatch_millennium_dos_secondary_list_input(game, scheduled, key_memory, std::nullopt);
    assert(key_input.accepted && key_input.checkpoint.next_instruction == 0xa0d6);
    assert(key_memory.apply(key_input.effects).accepted);
    setup = {"test-secondary-list-keyboard-fire", true, {}};
    word(0x09f0, 1); put(0x2f23, 1);
    assert(key_memory.apply(setup).accepted);
    key_input = dispatch_millennium_dos_secondary_list_input(game, scheduled, key_memory, std::nullopt);
    assert(key_input.accepted && key_input.checkpoint.next_instruction == 0x9fee
        && key_input.checkpoint.next_target == 0x9ebc);
    auto waiting = scheduled;
    waiting.next_instruction = 0x9ea6; waiting.next_target = 0x0b76;
    assert(millennium_dos_secondary_list_released(game, waiting, key_memory, std::nullopt) == false);
    setup = {"test-secondary-list-keyboard-release", true, {}};
    put(0x2f23, 0); put(0x2f36, 0);
    assert(key_memory.apply(setup).accepted);
    assert(millennium_dos_secondary_list_released(game, waiting, key_memory, std::nullopt) == true);
    const auto nav = navigate_millennium_dos_f4_list(game, list_memory, cs, 0xa0d6, 0x9fe1);
    assert(nav.accepted && nav.draw_clear && nav.selected == 1 && nav.draw_record == 123);
    scheduled.next_target = 0x9f03;
    assert(!dispatch_millennium_dos_secondary_list_input(game, scheduled, list_memory,
        MillenniumDosMouseState{64, 64, 1}).accepted);
}
