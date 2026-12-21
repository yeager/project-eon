#include "engine/millennium_dos_research_projects.hpp"
#include "engine/millennium_dos_research_completed_list.hpp"
#include "engine/millennium_dos_research_secondary_selection.hpp"
#include "engine/millennium_dos_research_completion.hpp"
#include "engine/millennium_dos_research_secondary_clock.hpp"
#include "engine/millennium_dos_research_kind_one_production.hpp"
#include "engine/millennium_dos_research_kind_zero_production.hpp"
#include "engine/millennium_dos_research_kind_one_return.hpp"

#include <cassert>

// The caller supplies the hash-admitted English executable. Project records,
// rates, code and initial base values come directly from its loaded image.
// The host arena, empty object pool, lookup and mouse/list returns are test
// fixtures. This exercises the adapters, not the live UI or startup.
void test_millennium_dos_research_production_chain(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000, lookup = 0x7000, bank = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-source-image", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    assert(game.size() == 54391 && to_hex(sha256(game))
        == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    for (unsigned i = 0; i < 65536; ++i)
        put(cs, i, i >= 0x100 && i - 0x100 < game.size() ? game[i - 0x100] : 0);
    assert(memory.apply(setup).accepted);

    // The first completed project is kind zero in the original image.
    // List construction is source-backed. The caller and hover are fixtures,
    // so this does not establish a live SDL click.
    {
        auto first = memory;
        setup = {"research-kind-zero-list-caller", true, {}};
        word(cs, 0xda20, 0x12cc); put(cs, 0xda13, 0); put(cs, 0xda1e, 0);
        put(cs, 0x07d8, 0); put(cs, 0x75a9, 0x40); word(cs, 0x75aa, 0x9d19);
        assert(first.apply(setup).accepted);
        const auto list = begin_millennium_dos_completed_list(game, first, 1, cs, 0x9d19, 0x76e9);
        assert(list.accepted && first.apply(list.effects).accepted);
        const auto copied = prepare_millennium_dos_completed_list(game, first, 1, cs, list);
        assert(copied.accepted && first.apply(copied.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x9a22) == 0);
        assert(first.read_dos_owned_byte(cs, 0x2823) == 100);
        setup = {"research-kind-zero-hover", true, {}};
        word(cs, 0x9726, 1); word(cs, 0x972c, 0x9a22);
        assert(first.apply(setup).accepted);
        assert(!select_millennium_dos_secondary_event(game, first, 1, cs, 0x4bf7, 0x9f1a).accepted);
        const auto selected = select_millennium_dos_secondary_event(game, first, 1, cs, 0x4bf7, 0x9f1d);
        assert(selected.accepted && selected.project == 1 && selected.next_instruction == 0x7fcd);
        assert(first.apply(selected.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x1302) == 1);
        assert(first.read_dos_owned_byte(cs, 0x1306) == 0);
        // The secondary clock uses the original project's rate and fraction.
        // The base and lookup below are controlled fixtures, not a live F9.
        setup = {"research-kind-zero-clock-fixture", true, {}};
        word(cs, 0x12dc, 7); word(cs, 0x86b4, 1); word(cs, 0xda22, 0x12cc);
        word(cs, 0x1046, 0); word(cs, 0x1048, lookup); word(lookup, 0, 0);
        word(cs, 0x1354, 0);
        word(cs, 0x0112, 4); word(cs, 0x0114, pool);
        word(cs, 0x0116, bank); word(bank, 132, 0x1234);
        word(cs, 0x27c4, 0x12cc); put(cs, 0xda26, 1); put(cs, 0xdb44, 0);
        word(cs, 0x93bb, 0); word(cs, 0x93bd, 0); word(cs, 0xda27, 0);
        put(cs, 0x12ce, 0x11); put(cs, 0x12d5, 3); put(cs, 0xda0b, 0);
        for (unsigned i = 0; i < 0x50; ++i) put(pool, 4 + i, 0);
        assert(first.apply(setup).accepted);
        assert(!plan_millennium_dos_kind_zero_production(game, first, 1, cs).accepted);
        unsigned ticks = 0;
        for (; ticks < 256; ++ticks) {
            const auto tick = advance_millennium_dos_research_secondary_clock(game, first, 1, cs);
            if (!tick.accepted) break;
            assert(first.apply(tick.effects).accepted);
        }
        assert(ticks < 256 && first.read_dos_owned_byte(cs, 0x2822) == 99);
        const auto carry = plan_millennium_dos_kind_zero_production(game, first, 1, cs);
        assert(carry.accepted && first.apply(carry.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x2822) == 100);
        const auto probe = probe_millennium_dos_kind_zero_production(game, first, carry);
        assert(probe.accepted && probe.source == 0x8be6 && probe.slot == 0x1354
            && probe.next_instruction == 0x89a4 && probe.target == 0x8b09);
        assert(!probe_millennium_dos_kind_zero_production(game, first, {}).accepted);
        auto detached = probe;
        detached.source = 0x8c02;
        assert(!allocate_millennium_dos_kind_zero_production(game, first, carry, detached).accepted);
        auto inconsistent = first;
        setup = {"research-kind-zero-inconsistent-bitmap", true, {}};
        put(cs, 0x93bb, 0x80);
        assert(inconsistent.apply(setup).accepted);
        assert(!allocate_millennium_dos_kind_zero_production(game, inconsistent, carry, probe).accepted);
        const auto allocation = allocate_millennium_dos_kind_zero_production(game, first, carry, probe);
        assert(allocation.accepted && allocation.next_instruction == 0x89a9
            && allocation.destination == 4 && allocation.pool_segment == pool);
        assert(first.apply(allocation.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x93bb) == 0x80);
        assert(first.read_dos_owned_byte(cs, 0xda27) == 1);
        auto stale = allocation;
        ++stale.memory_revision;
        assert(!initialize_millennium_dos_kind_zero_object(game, first, carry, stale).accepted);
        const auto initialized = initialize_millennium_dos_kind_zero_object(game, first, carry, allocation);
        assert(initialized.accepted && initialized.next_instruction == 0x89f0);
        assert(first.apply(initialized.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x1354) == 4);
        assert(first.read_dos_owned_byte(cs, 0x1356) == 1);
        assert(first.read_dos_owned_byte(cs, 0xda0b) == 1);
        assert(first.read_dos_owned_byte(pool, 4) == 1);
        assert(first.read_dos_owned_byte(pool, 9) == '0');
        assert(first.read_dos_owned_byte(pool, 10) == '1');
        assert(first.read_dos_owned_byte(pool, 4 + 0x0e) == 0x11);
        assert(first.read_dos_owned_byte(pool, 4 + 0x18) == 3);
        assert(first.read_dos_owned_byte(pool, 4 + 0x1a) == 2);
        auto detached_object = initialized;
        ++detached_object.memory_revision;
        assert(!finish_millennium_dos_kind_zero_initialization(game, first, carry, detached_object).accepted);
        const auto finished = finish_millennium_dos_kind_zero_initialization(game, first, carry, initialized);
        assert(finished.accepted && finished.next_instruction == 0x890b && finished.next_target == 0xbcf4);
        assert(first.apply(finished.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0xdb19) == 1);
        assert(first.read_dos_owned_byte(cs, 0xda29) == 1);
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
        prior.status_update_dispatch = true; prior.status_update_selector_one = true;
        prior.research_timer_phase = 5; prior.next_instruction = 0x890b; prior.next_target = 0xbcf4;
        prior.research_timer_project = 1; prior.research_timer_saved_da20 = 0x12cc; prior.si = 0x281c;
        const auto returned = finish_millennium_dos_research_object_return(game, first, prior);
        assert(returned.accepted && returned.memory && returned.checkpoint.research_timer_phase == 6
            && returned.checkpoint.next_instruction == 0xb2b4);
        auto detached_return = prior; ++detached_return.si;
        assert(!finish_millennium_dos_research_object_return(game, first, detached_return).accepted);
    }

    setup = {"research-host-fixture", true, {}};
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, bank);
    word(cs, 0x1046, 0); word(cs, 0x1048, lookup); word(lookup, 0, 0);
    word(cs, 0xda20, 0x12cc); word(cs, 0xda22, 0x12cc); word(cs, 0xda27, 0);
    word(cs, 0x86b4, 1); put(cs, 0xda13, 1); put(cs, 0xda1e, 0);
    word(cs, 0x9726, 2); word(cs, 0x972a, 0x281c);
    word(cs, 0x972c, 0x2838); word(cs, 0x972e, 5);
    for (unsigned i = 0; i < 32 * 0x50; ++i) put(pool, 4 + i, 0);
    // The sound adapter only reads the selected item's pointer from this bank.
    for (unsigned i = 0; i < 0x100; ++i) put(bank, i, 0);
    assert(memory.apply(setup).accepted);

    assert(memory.read_dos_owned_byte(cs, 0x283f) == 1);
    assert(!select_millennium_dos_research_project(game, memory, cs, 0x9ebc, 0x9eda).accepted);
    const auto selected = select_millennium_dos_research_project(game, memory, cs, 0x9ebc, 0x9edb);
    assert(selected.accepted && selected.project == 0x1d && selected.progress == 1);
    assert(memory.apply(selected.effects).accepted);
    unsigned ticks = 0;
    while (memory.read_dos_owned_byte(cs, 0x283f) != 100 && ticks < 250) {
        auto step = advance_millennium_dos_research_clock_first(game, memory, 1, cs);
        if (!step.accepted) {
            step = plan_millennium_dos_research_completion(game, memory, 1, cs);
            assert(step.accepted && memory.apply(step.effects).accepted);
            const auto sound = return_millennium_dos_research_completion_sound(game, memory, step);
            assert(sound.accepted && memory.apply(sound.effects).accepted);
            const auto done = finish_millennium_dos_research_completion(game, memory, step, sound.returned);
            assert(done.accepted && memory.apply(done.effects).accepted);
            assert(!finish_millennium_dos_research_completion(game, memory, step, sound.returned).accepted);
        } else {
            assert(memory.apply(step.effects).accepted);
        }
        ++ticks;
    }
    assert(ticks == 198 && memory.read_dos_owned_byte(cs, 0x283f) == 100);

    setup = {"research-completed-list-caller", true, {}};
    put(cs, 0xda13, 0); put(cs, 0x75a9, 0x40); put(cs, 0x75aa, 0x19); put(cs, 0x75ab, 0x9d);
    assert(memory.apply(setup).accepted);
    const auto list = begin_millennium_dos_completed_list(game, memory, 1, cs, 0x9d19, 0x76e9);
    assert(list.accepted && memory.apply(list.effects).accepted);
    const auto copied = prepare_millennium_dos_completed_list(game, memory, 1, cs, list);
    assert(copied.accepted && memory.apply(copied.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x9a22) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x9a3e) == 1);
    setup = {"research-completed-list-input", true, {}};
    word(cs, 0x9726, 2); word(cs, 0x972c, 0x9a3e);
    assert(memory.apply(setup).accepted);
    assert(!select_millennium_dos_secondary_event(game, memory, 1, cs, 0x4bf7, 0x9f1a).accepted);
    const auto second = select_millennium_dos_secondary_event(game, memory, 1, cs, 0x4bf7, 0x9f1d);
    assert(second.accepted && second.project == 0x1d && memory.apply(second.effects).accepted);

    // Both selections reference the same record and share its fractional
    // byte. Advance the first clock before the second on every tick.
    ticks = 0;
    while (ticks < 250) {
        const auto first = advance_millennium_dos_research_clock_first(game, memory, 1, cs);
        assert(first.accepted && memory.apply(first.effects).accepted);
        const auto step = advance_millennium_dos_research_secondary_clock(game, memory, 1, cs);
        if (!step.accepted) break;
        assert(memory.apply(step.effects).accepted);
        ++ticks;
    }
    assert(ticks == 99);
    const auto carry = plan_millennium_dos_kind_one_production(game, memory, 1, cs);
    assert(carry.accepted && memory.apply(carry.effects).accepted);
    const auto probe = probe_millennium_dos_kind_one_allocation(game, memory, carry);
    assert(probe.accepted && probe.target == 0x8b09);
    auto detached = probe;
    ++detached.slot;
    assert(!allocate_millennium_dos_kind_one_object(game, memory, carry, detached).accepted);
    const auto allocation = allocate_millennium_dos_kind_one_object(game, memory, carry, probe);
    assert(allocation.accepted && memory.apply(allocation.effects).accepted);
    assert(!allocate_millennium_dos_kind_one_object(game, memory, carry, probe).accepted);
    const auto object = initialize_millennium_dos_kind_one_object(game, memory, carry, allocation);
    assert(object.accepted && memory.apply(object.effects).accepted);
    const auto finish = finish_millennium_dos_kind_one_initialization(game, memory, carry, object);
    assert(finish.accepted && memory.apply(finish.effects).accepted);
    assert(memory.read_dos_owned_byte(pool, allocation.destination) == 2);
    assert(memory.read_dos_owned_byte(cs, 0x93bb) == 0x80);
    assert(memory.read_dos_owned_byte(cs, 0xda27) == 1);
}
