#include "engine/millennium_dos_research_completion.hpp"
#include "engine/millennium_dos_research_kind_seven.hpp"
#include "engine/millennium_dos_research_kind_one_production.hpp"
#include "engine/millennium_dos_research_kind_one_return.hpp"
#include "engine/millennium_dos_object_scan.hpp"
#include "engine/millennium_dos_object_activity.hpp"
#include "engine/millennium_dos_resource_assignment.hpp"

#include <cassert>

// The game span is the admitted English executable, supplied in place.
void test_millennium_dos_research_completion(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x5000, project = 0x1d, second_project = 0x39;
    constexpr unsigned record = 0x281bU + project;
    constexpr unsigned second_record = 0x281bU + second_project;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-completion-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(cs, at, static_cast<std::uint8_t>(value));
        put(cs, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    {
        // The bundled slot selects kind 7 at $00c5. The 99% carry and
        // saturation are explicit boundary fixtures, not a live save.
        NativeRuntimeMemory seven;
        setup = {"test-research-kind-seven-source", true, {}};
        for (const auto& [start, count] : {std::pair{0x8846U, 0x5fU}, {0x86b6U, 0x11U},
                 {0x88a5U, 0x77U}, {0x891cU, 0x10U}, {0x8a9bU, 0x11U}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
        constexpr unsigned at = 0x28e0;
        word(0x1302, 0xc5); word(0x12dc, 100); word(0xda22, 0x12cc); word(0x86b4, 1);
        put(cs, 0x1300, 0); put(cs, 0x1301, 0); put(cs, 0x1306, 99);
        put(cs, at, 7); put(cs, at + 6U, 99); put(cs, at + 0x18U, 240); put(cs, at + 0x19U, 100);
        put(cs, 0x134a, 199); put(cs, 0xdb19, 1); put(cs, 0xdb1a, 2); put(cs, 0xdb1b, 0);
        assert(seven.apply(setup).accepted);
        const auto carry = plan_millennium_dos_research_kind_seven(game, seven, 1, cs);
        assert(carry.accepted && carry.next_instruction == 0x890b && carry.next_target == 0xbcf4);
        auto success = seven;
        assert(success.apply(carry.effects).accepted);
        assert(success.read_dos_owned_byte(cs, at + 6U) == 100);
        assert(success.read_dos_owned_byte(cs, at + 0x19U) == 84);
        assert(success.read_dos_owned_byte(cs, 0x134a) == 200);
        assert(success.read_dos_owned_byte(cs, 0xdb19) == 0x81);
        assert(success.read_dos_owned_byte(cs, 0xda29) == 3);
        assert(!plan_millennium_dos_research_kind_seven(game, success, 1, cs).accepted);
        setup = {"test-research-kind-seven-saturation", true, {}};
        put(cs, 0x134a, 200);
        assert(seven.apply(setup).accepted);
        const auto saturated = plan_millennium_dos_research_kind_seven(game, seven, 1, cs);
        assert(saturated.accepted && saturated.next_instruction == 0x86e2 && !saturated.next_target);
        assert(seven.apply(saturated.effects).accepted);
        assert(seven.read_dos_owned_byte(cs, 0x1300) == 6 && seven.read_dos_owned_byte(cs, 0x1301) == 6);
        assert(seven.read_dos_owned_byte(cs, at + 6U) == 99);
        assert(seven.read_dos_owned_byte(cs, 0xdb19) == 1);
        setup = {"test-research-kind-seven-corrupt", true, {}};
        put(cs, 0x8a9b, static_cast<std::uint8_t>(game[0x899b] ^ 1U));
        assert(seven.apply(setup).accepted);
        assert(!plan_millennium_dos_research_kind_seven(game, seven, 1, cs).accepted);
    }
    {
        NativeRuntimeMemory assignment_memory;
        setup = {"test-resource-assignment-source", true, {}};
        for (const auto& [start, count] : {std::pair{0xc3f7U, 0x6bU}, {0x7b95U, 3U}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
        word(0x0112, 0x1000); word(0x0114, pool); word(0xda27, 3); word(0xda33, 0);
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned at = 0x1000U + i * 0x50U;
            put(pool, at, i ? 2 : 1); put(pool, at + 0x1aU, 12);
            put(pool, at + 0x16U, 0); put(pool, at + 0x17U, 0);
            put(pool, at + 0x40U, i == 2 ? 1 : 0); put(pool, at + 0x4bU, 0);
        }
        assert(assignment_memory.apply(setup).accepted);
        const auto first = assign_millennium_dos_resource(game, assignment_memory, cs, 0, 0x0f00);
        assert(first.accepted && first.object == 0x1050 && first.ax == 2 && first.target == 0xbcf4);
        auto assigned = assignment_memory;
        assert(assigned.apply(first.effects).accepted && assigned.read_dos_owned_byte(pool, 0x109b) == 0x90);
        const auto second = assign_millennium_dos_resource(game, assignment_memory, cs, 1, 0x0300);
        assert(second.accepted && second.object == 0x10a0 && second.ax == 0x82);
        auto second_assigned = assignment_memory;
        assert(second_assigned.apply(second.effects).accepted && second_assigned.read_dos_owned_byte(pool, 0x10eb) == 0x84);
        const auto none = assign_millennium_dos_resource(game, assignment_memory, cs, 15, std::nullopt);
        assert(none.accepted && none.next_instruction == 0x7b98 && none.effects.effects.empty());
        assert(!assign_millennium_dos_resource(game, assignment_memory, cs, 0, std::nullopt).accepted);
        setup = {"test-resource-assignment-ineligible", true, {}};
        put(pool, 0x1066, 1);
        assert(assignment_memory.apply(setup).accepted);
        const auto blocked = assign_millennium_dos_resource(game, assignment_memory, cs, 0, std::nullopt);
        assert(blocked.accepted && blocked.next_instruction == 0x7b98);
    }
    for (const auto& [start, count] : {std::pair{0x87d4U, 0x4fU}, {0x86b6U, 0x11U},
             {0x7b75U, 10U}, {0x6bc2U, 8U}, {0x86d0U, 0x15U},
             {0x8823U, 0x82U}, {0x88a5U, 0x69U}, {0x891cU, 12U}, {0x89f1U, 0x35U},
             {0x8a49U, 0x43U}, {0x8b09U, 0x4bU}, {0x8c56U, 0x1aU},
             {0xbcadU, 2U}, {0xbcc5U, 0x2fU}, {0xbcf4U, 0x38U}, {0xbd2cU, 0x31U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    word(0x12fa, project); word(0x12ce, project); word(0xda20, 0x4567); put(cs, 0xda09, 0);
    put(cs, record, 4); put(cs, record + 1U, 0);
    word(record + 2U, 0x46); put(cs, record + 7U, 98);
    put(cs, record + 0x18U, 200); put(cs, record + 0x19U, 200);
    word(0x0112, 0x1000); word(0x0114, pool); word(0xda27, 0);
    word(0x0116, 0x6000); put(0x6000, 0x8c, 0x34); put(0x6000, 0x8d, 0x12);
    put(cs, 0xdad7, 0); put(cs, 0xda41, 0);
    for (unsigned i = 0; i < 0x2a; ++i) put(cs, 0xda6fU + i, static_cast<std::uint8_t>(i));
    word(0xdb00, 0x11); word(0xdb02, 0x0203); word(0xdb08, 0);
    put(cs, 0xdb1c + project - 8U, 0);
    for (unsigned i = 0; i < 4; ++i) put(cs, 0x93bbU + i, 0);
    for (unsigned i = 0; i < 3; ++i) put(cs, 0xdb19U + i, 0);
    for (unsigned i = 0; i < 0x50; ++i) put(pool, 0x1000U + i, 0xa5);
    assert(memory.apply(setup).accepted);

    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.status_update_dispatch = true; sequence.status_update_selector_one = true;
    sequence.next_instruction = 0x7b75; sequence.next_target = 0x6bc2;
    const auto entry = begin_millennium_dos_research_timer(game, sequence, memory);
    assert(entry.accepted && entry.saved_da20 == 0x4567 && entry.next_instruction == 0x87d4);
    assert(memory.apply(entry.effects).accepted);
    sequence.next_instruction = 0x87d4; sequence.next_target = 0;
    assert(!begin_millennium_dos_research_timer(game, sequence, memory).accepted);
    // The first event skips inactive records and suppresses the rate when
    // bit $40 is set. The 99-to-100 carry goes through the sound call.
    for (const unsigned progress : {0U, 1U, 98U, 99U, 100U}) {
        for (const unsigned rate : {0U, 1U, 127U, 128U, 254U, 255U}) {
            for (const unsigned fraction : {0U, 1U, 127U, 128U, 254U, 255U}) {
                for (const unsigned flags : {0U, 0x40U}) {
                    auto trial = memory;
                    setup = {"test-research-first-boundary", true, {}};
                    put(cs, record + 1U, static_cast<std::uint8_t>(flags));
                    put(cs, record + 7U, static_cast<std::uint8_t>(progress));
                    put(cs, record + 0x18U, static_cast<std::uint8_t>(rate));
                    put(cs, record + 0x19U, static_cast<std::uint8_t>(fraction));
                    assert(trial.apply(setup).accepted);
                    const auto next = advance_millennium_dos_research_clock_first(game, trial, 1, cs);
                    const unsigned sum = (flags ? 0U : rate) + fraction;
                    if (progress == 99U && sum > 255U) {
                        assert(!next.accepted);
                        continue;
                    }
                    assert(next.accepted && trial.apply(next.effects).accepted);
                    const bool increment = progress && progress < 100U && sum > 255U;
                    assert(trial.read_dos_owned_byte(cs, record + 7U) == progress + (increment ? 1U : 0U));
                    assert(trial.read_dos_owned_byte(cs, record + 0x19U) == (progress ? sum & 255U : fraction));
                    if (increment) assert(trial.read_dos_owned_byte(cs, 0x12ff) == progress + 1U);
                }
            }
        }
    }
    const auto tick = advance_millennium_dos_research_clock_first(game, memory, 1, cs);
    assert(tick.accepted && tick.next_instruction == 0x8846);
    assert(memory.apply(tick.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(record + 7U)) == 99);
    assert(memory.read_dos_owned_byte(cs, 0x12ff) == 99);
    const auto request = plan_millennium_dos_research_completion(game, memory, 1, cs);
    assert(request.accepted && request.project == project && request.next_instruction == 0x8823
        && request.next_target == 0xbcf4);
    assert(memory.apply(request.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(record + 0x19U)) == 88);
    MillenniumDosResearchSoundReturn sound{1, cs, project, 0x8823, false, false};
    assert(!finish_millennium_dos_research_completion(game, memory, request, sound).accepted);
    {
        auto detached = memory;
        setup = {"test-research-sound-lookup-corrupt", true, {}};
        put(cs, 0xbcec, static_cast<std::uint8_t>(game[0xbbec] ^ 1U));
        assert(detached.apply(setup).accepted);
        assert(!return_millennium_dos_research_completion_sound(game, detached, request).accepted);
    }
    const auto dispatched = return_millennium_dos_research_completion_sound(game, memory, request);
    assert(dispatched.accepted && memory.apply(dispatched.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda46) == 2);
    assert(memory.read_dos_owned_byte(cs, 0xda48) == 0x34);
    assert(memory.read_dos_owned_byte(cs, 0xda75) == 0);
    assert(memory.read_dos_owned_byte(cs, 0xdad7) == 1);
    const auto completed = finish_millennium_dos_research_completion(game, memory, request, dispatched.returned);
    assert(completed.accepted && completed.next_instruction == 0x8846);
    assert(memory.apply(completed.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(record + 7U)) == 100);
    assert(memory.read_dos_owned_byte(cs, 0x12ff) == 100);
    assert(memory.read_dos_owned_byte(pool, 0x101a) == 0xa5);

    // The second event is independently selected. Only this dispatch creates output.
    setup = {"test-research-secondary-source", true, {}};
    word(0x12dc, 7); put(cs, 0x1300, 0); put(cs, 0x1301, 0); word(0x1302, second_project);
    put(cs, second_record, 5); put(cs, second_record + 6U, 99);
    put(cs, second_record + 0x18U, 200); put(cs, second_record + 0x19U, 100);
    assert(memory.apply(setup).accepted);
    const auto secondary = plan_millennium_dos_research_secondary_output(game, memory, 1, cs);
    assert(secondary.accepted && secondary.next_instruction == 0x88a5);
    assert(memory.apply(secondary.effects).accepted);
    const auto output = finish_millennium_dos_research_secondary_output(game, memory, secondary);
    assert(output.accepted && output.next_instruction == 0x890b && output.next_target == 0xbcf4);
    assert(memory.apply(output.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(record + 7U)) == 100);
    assert(memory.read_dos_owned_byte(cs, 0x1306) == 100);
    assert(memory.read_dos_owned_byte(cs, 0x93bb) == 0x80);
    assert(memory.read_dos_owned_byte(cs, 0xdb19) == 0x20);
    assert(memory.read_dos_owned_byte(cs, 0xda29) == 1);
    assert(memory.read_dos_owned_byte(pool, 0x100e) == project);
    assert(memory.read_dos_owned_byte(pool, 0x101a) == 6);
    assert(memory.read_dos_owned_byte(pool, 0x1018) == 3);
    assert(memory.read_dos_owned_byte(pool, 0x104b) == 2);
    assert(memory.read_dos_owned_byte(pool, 0x1040) == 0xa5);
    assert(!finish_millennium_dos_research_secondary_output(game, memory, secondary).accepted);

    // Kind one has a distinct production handler. Probe the actual slot
    // lookup without allocating an object or assuming a free slot.
    NativeRuntimeMemory kind_one;
    setup = {"test-kind-one-production", true, {}};
    for (const auto& [start, count] : {std::pair{0x8846U, 0x7fU}, {0x88c5U, 0x46U}, {0x86b6U, 0x11U},
             {0x891cU, 4U}, {0x8976U, 5U}, {0x8999U, 8U}, {0x89a1U, 0x50U},
             {0x894aU, 0x26U}, {0x4241U, 0x14U}, {0x8b09U, 0x51U},
             {0x8c02U, 0x1aU}, {0x8caaU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    word(0x1302, project); put(cs, 0x1300, 0); put(cs, 0x1301, 0); put(cs, 0x1306, 99);
    word(0x12dc, 7); word(0xda20, 0x12cc); word(0xda22, 0x12cc); word(0x86b4, 1);
    put(cs, record, 1); put(cs, record + 6U, 99);
    put(cs, record + 0x18U, 200); put(cs, record + 0x19U, 100);
    word(0x40ed, 0); word(0x1046, 0x100); word(0x1048, pool);
    word(0x0112, 0x1000); word(0x0114, pool); word(0xda27, 1);
    put(cs, 0xda0c, 9); put(cs, 0x12ce, 0x34); put(cs, 0x12d5, 0x56);
    put(cs, 0xdb19, 0x80); put(cs, 0xdb1a, 1); put(cs, 0xdb1b, 0); put(cs, 0xda29, 0);
    for (unsigned i = 0; i < 0x50; ++i) put(pool, 0x1050U + i, 0xa5);
    for (unsigned i = 0; i < 4; ++i) put(cs, 0x93bbU + i, i ? 0 : 0x80);
    put(pool, 0x100, 4); put(pool, 0x101, 0);
    for (unsigned i = 0; i < 8; ++i) word(0x12ccU + 0x88U + i * 4U, i == 4 ? 0 : 1);
    word(0x12ccU + 0x88U + 16U + 2U, 0);
    assert(kind_one.apply(setup).accepted);
    const auto carry = plan_millennium_dos_kind_one_production(game, kind_one, 1, cs);
    assert(carry.accepted && carry.next_instruction == 0x88a5 && carry.project == project);
    assert(kind_one.apply(carry.effects).accepted);
    const auto allocation = probe_millennium_dos_kind_one_allocation(game, kind_one, carry);
    assert(allocation.accepted && allocation.next_instruction == 0x89a4 && allocation.target == 0x8b09
        && allocation.slot == 0x12ccU + 0x88U + 16U && allocation.source == 0x8c02);
    const auto allocated = allocate_millennium_dos_kind_one_object(game, kind_one, carry, allocation);
    assert(allocated.accepted && allocated.next_instruction == 0x89a4 && allocated.pool_segment == pool
        && allocated.destination == 0x1050 && allocated.slot == allocation.slot && allocated.source == 0x8c02);
    auto allocated_memory = kind_one;
    assert(allocated_memory.apply(allocated.effects).accepted);
    assert(allocated_memory.read_dos_owned_byte(cs, 0x93bb) == 0xc0);
    assert(allocated_memory.read_dos_owned_byte(cs, 0xda27) == 2);
    const auto initialized = initialize_millennium_dos_kind_one_object(game, allocated_memory, carry, allocated);
    assert(initialized.accepted && initialized.next_instruction == 0x89f0);
    auto object_memory = allocated_memory;
    assert(object_memory.apply(initialized.effects).accepted);
    assert(object_memory.read_dos_owned_byte(cs, allocation.slot) == 0x50);
    assert(object_memory.read_dos_owned_byte(cs, allocation.slot + 1U) == 0x10);
    assert(object_memory.read_dos_owned_byte(cs, 0xda0c) == 10);
    assert(object_memory.read_dos_owned_byte(pool, 0x1055) == '1');
    assert(object_memory.read_dos_owned_byte(pool, 0x1056) == '0');
    assert(object_memory.read_dos_owned_byte(pool, 0x105e) == 0x34);
    assert(object_memory.read_dos_owned_byte(pool, 0x1068) == 0x56);
    assert(object_memory.read_dos_owned_byte(pool, 0x106a) == 2);
    assert(object_memory.read_dos_owned_byte(pool, 0x109f) == 0);
    assert(!initialize_millennium_dos_kind_one_object(game, object_memory, carry, allocated).accepted);
    {
        // A pool pointer that aliases the executing caller must be rejected
        // even when those bytes are owned and the allocation bit is valid.
        auto alias = kind_one;
        setup = {"test-kind-one-code-alias", true, {}};
        word(0x0112, 0x8951); word(0x0114, cs);
        assert(alias.apply(setup).accepted);
        const auto alias_probe = probe_millennium_dos_kind_one_allocation(game, alias, carry);
        const auto alias_allocation = allocate_millennium_dos_kind_one_object(game, alias, carry, alias_probe);
        assert(alias_allocation.accepted && alias_allocation.destination == 0x89a1);
        assert(alias.apply(alias_allocation.effects).accepted);
        assert(!initialize_millennium_dos_kind_one_object(game, alias, carry, alias_allocation).accepted);
    }
    const auto completion = finish_millennium_dos_kind_one_initialization(game, object_memory, carry, initialized);
    assert(completion.accepted && completion.next_instruction == 0x890b && completion.next_target == 0xbcf4);
    assert(object_memory.apply(completion.effects).accepted);
    assert(object_memory.read_dos_owned_byte(cs, 0xdb19) == 0x82);
    assert(object_memory.read_dos_owned_byte(cs, 0xda29) == 3);
    assert(!finish_millennium_dos_kind_one_initialization(game, object_memory, carry, initialized).accepted);
    MillenniumDosPostGxSequenceCheckpoint detached_return;
    detached_return.generation = carry.generation;
    detached_return.game_segment = cs;
    detached_return.research_timer_phase = 5;
    detached_return.research_timer_project = project;
    detached_return.next_instruction = 0x890b;
    detached_return.next_target = 0xbcf4;
    assert(!finish_millennium_dos_kind_one_return(game, object_memory, detached_return).accepted);
    auto detached_allocation = allocation; detached_allocation.slot++;
    assert(!allocate_millennium_dos_kind_one_object(game, kind_one, carry, detached_allocation).accepted);
    assert(!allocate_millennium_dos_kind_one_object(game, allocated_memory, carry, allocation).accepted);
    setup = {"test-kind-one-no-slot", true, {}};
    word(allocation.slot, 1);
    assert(kind_one.apply(setup).accepted);
    const auto full = probe_millennium_dos_kind_one_allocation(game, kind_one, carry);
    assert(full.accepted && full.next_instruction == 0x89a0 && !full.target);
    setup = {"test-kind-one-detached-code", true, {}};
    put(cs, 0x4241, static_cast<std::uint8_t>(game[0x4141] ^ 1U));
    assert(kind_one.apply(setup).accepted);
    assert(!probe_millennium_dos_kind_one_allocation(game, kind_one, carry).accepted);
    {
        NativeRuntimeMemory scan_memory;
        setup = {"test-object-scan", true, {}};
        for (unsigned i = 0; i < 0x15U; ++i) put(cs, 0xb2b4U + i, game[0xb1b4U + i]);
        for (const auto& [start, size] : {std::pair{0xb2c9U, 0x32U}, {0xb390U, 3U},
                 {0x7b75U, 10U}, {0x7bdcU, 6U}})
            for (unsigned i = 0; i < size; ++i) put(cs, start + i, game[start - 0x100U + i]);
        word(0x0112, 0x1000); word(0x0114, pool); word(0xda27, 1);
        for (unsigned i = 0; i < 4; ++i) put(cs, 0x93bbU + i, i ? 0 : 0x40);
        put(pool, 0x1000, 0); put(pool, 0x1050, 2);
        for (unsigned i = 0; i < 4; ++i) put(pool, 0x1060U + i, 0);
        put(pool, 0x106a, 2);
        put(pool, 0x1090, 0);
        assert(scan_memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint scan_request;
        scan_request.generation = 1; scan_request.game_segment = cs;
        scan_request.status_update_dispatch = scan_request.status_update_selector_one = true;
        scan_request.research_timer_phase = 6; scan_request.next_instruction = 0xb2b4;
        const auto scan = scan_millennium_dos_first_object(game, scan_memory, scan_request);
        assert(scan.accepted && scan.index == 1 && scan.type == 2 && scan.object_offset == 0x1050
            && scan.pool_segment == pool && scan.remaining == 1 && scan.checkpoint.next_instruction == 0xb2c9);
        const auto exhausted = advance_millennium_dos_object_scan(game, scan_memory, scan_request, scan);
        assert(exhausted.accepted && exhausted.checkpoint.next_instruction == 0x7be2
            && exhausted.checkpoint.research_timer_phase == 0);
        const auto live_exhausted = advance_millennium_dos_live_object_scan(game, scan_memory, scan_request);
        assert(live_exhausted.accepted && live_exhausted.checkpoint.next_instruction == 0x7be2
            && !live_exhausted.checkpoint.research_timer_phase);
        auto detached = scan; ++detached.object_offset;
        assert(!advance_millennium_dos_object_scan(game, scan_memory, scan_request, detached).accepted);
        setup = {"test-object-scan-activity", true, {}};
        put(pool, 0x1090, 1);
        assert(scan_memory.apply(setup).accepted);
        assert(!advance_millennium_dos_object_scan(game, scan_memory, scan_request, scan).accepted);
        auto active_scan = scan_millennium_dos_first_object(game, scan_memory, scan_request);
        const auto activity = advance_millennium_dos_object_scan(game, scan_memory, scan_request, active_scan);
        assert(activity.accepted && activity.checkpoint.next_instruction == 0xb2e4);
        const auto no_call = resolve_millennium_dos_object_activity(
            game, scan_memory, scan_request, active_scan, activity);
        assert(no_call.accepted && no_call.checkpoint.next_instruction == 0x7be2);
        for (const auto& [direction, ip, target] : {
                 std::tuple{6U, 0xb2f8U, 0xc462U}, {12U, 0xb2f3U, 0xc4deU}}) {
            setup = {"test-object-activity-direction-" + std::to_string(direction), true, {}};
            put(pool, 0x106a, static_cast<std::uint8_t>(direction));
            assert(scan_memory.apply(setup).accepted);
            active_scan = scan_millennium_dos_first_object(game, scan_memory, scan_request);
            const auto pending = advance_millennium_dos_object_scan(game, scan_memory, scan_request, active_scan);
            const auto call = resolve_millennium_dos_object_activity(
                game, scan_memory, scan_request, active_scan, pending);
            assert(call.accepted && call.checkpoint.next_instruction == ip
                && call.checkpoint.next_target == target && call.ax == direction);
        }
        {
            auto handlers = scan_memory;
            setup = {"test-object-activity-source", true, {}};
            for (const auto& [start, size] : {std::pair{0xc462U, 0x10aU}, {0xb72bU, 0x91U}, {0xc26dU, 16U}})
                for (unsigned i = 0; i < size; ++i) put(cs, start + i, game[start - 0x100U + i]);
            for (unsigned i = 0; i < 0x50; ++i)
                put(pool, 0x1050U + i, i == 0 ? 2 : i == 0x0e ? 0x11 : i == 0x1a ? 6
                    : i == 0x40 ? 1 : i == 0x22 ? 0xe8 : i == 0x23 ? 3 : 0);
            word(0xada6, 0); word(0xdb06, 0);
            for (unsigned i = 0; i < 15; ++i) word(0x130aU + 2U * i, i == 0 ? 49000 : 0);
            assert(handlers.apply(setup).accepted);
            auto scanned = scan_millennium_dos_first_object(game, handlers, scan_request);
            auto call = advance_millennium_dos_object_scan_impl(game, handlers, scan_request, scanned, true);
            auto step = prepare_millennium_dos_object_activity(game, handlers, scan_request, scanned, call);
            assert(step.accepted && step.next_instruction == 0xc4a5 && step.target == 0xb72b);
            const auto live = advance_millennium_dos_live_object_scan(game, handlers, scan_request);
            assert(live.accepted && live.checkpoint.research_timer_phase == 7
                && live.checkpoint.next_instruction == 0xc4a5 && live.checkpoint.next_target == 0xb72b
                && live.checkpoint.si == 0x1050);
            auto changed = handlers;
            auto live_changed = handlers;
            assert(live_changed.apply(live.effects).accepted);
            assert(changed.apply(step.effects).accepted);
            assert(live_changed.checksum() == changed.checksum());
            assert(changed.read_dos_owned_byte(cs, 0x130a) == 0x50
                && changed.read_dos_owned_byte(cs, 0x130b) == 0xc3);
            setup = {"test-object-activity-state-twelve", true, {}};
            put(pool, 0x106a, 12); put(pool, 0x109b, 0x80);
            assert(handlers.apply(setup).accepted);
            scanned = scan_millennium_dos_first_object(game, handlers, scan_request);
            call = advance_millennium_dos_object_scan_impl(game, handlers, scan_request, scanned, true);
            step = prepare_millennium_dos_object_activity(game, handlers, scan_request, scanned, call);
            assert(step.accepted && step.next_instruction == 0xb2f8 && !step.target);
            const auto no_op = advance_millennium_dos_live_object_scan(game, handlers, scan_request);
            assert(no_op.accepted && no_op.checkpoint.next_instruction == 0xb2f8);
            assert(handlers.apply(step.effects).accepted && handlers.read_dos_owned_byte(pool, 0x109b) == 0);
            const auto resumed = resume_millennium_dos_object_scan(game, handlers, no_op.checkpoint);
            assert(resumed.accepted && resumed.checkpoint.next_instruction == 0x7be2);
            {
                auto direction_memory = handlers;
                setup = {"test-object-activity-equal-direction-source", true, {}};
                for (unsigned i = 0; i < 0x75U; ++i) put(cs, 0xb62eU + i, game[0xb52eU + i]);
                word(0xada4, 0); word(0xada8, 0); word(0xadaa, 0);
                put(cs, 0xdb1e, 1); put(pool, 0x105e, 0x0a);
                assert(direction_memory.apply(setup).accepted);
                const auto pending_direction = advance_millennium_dos_live_object_scan(game, direction_memory, scan_request);
                assert(pending_direction.accepted && pending_direction.checkpoint.next_instruction == 0xc4f3
                    && pending_direction.checkpoint.next_target == 0xb72b);
                assert(direction_memory.apply(pending_direction.effects).accepted);
                auto unequal = direction_memory;
                const auto direction = return_millennium_dos_object_activity_direction(
                    game, direction_memory, pending_direction.checkpoint);
                assert(direction.accepted && direction_memory.apply(direction.effects).accepted);
                assert(direction_memory.read_dos_owned_byte(pool, 0x1061) == 0x0b
                    && direction_memory.read_dos_owned_byte(pool, 0x1062) == 3
                    && direction_memory.read_dos_owned_byte(pool, 0x106a) == 3
                    && direction_memory.read_dos_owned_byte(pool, 0x105f) == 0x11
                    && direction_memory.read_dos_owned_byte(cs, 0xdb1e) == 0);
                assert(resume_millennium_dos_object_scan(game, direction_memory, direction.checkpoint).accepted);
                setup = {"test-object-activity-unequal-direction", true, {}};
                put(pool, 0x105e, 0x0c);
                put(cs, 0xdb20, 1);
                assert(unequal.apply(setup).accepted);
                assert(!return_millennium_dos_object_activity_direction(
                    game, unequal, pending_direction.checkpoint).accepted);
                setup = {"test-object-activity-unequal-source", true, {}};
                for (const auto& [start, count] : {std::pair{0x3000U, 0x1036U},
                         {0x5d00U, 0x2b4U}, {0xb691U, 0x9aU}})
                    for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
                for (unsigned i = 0; i < 0x12U; ++i) put(cs, 0xad94U + i, 0);
                assert(unequal.apply(setup).accepted);
                const auto different = return_millennium_dos_object_activity_direction(
                    game, unequal, pending_direction.checkpoint);
                assert(different.accepted && unequal.apply(different.effects).accepted);
                // Independent 16-bit execution of $b72b for mode $0c,
                // target $11 and type 2 yields $03cf and packed $0f00/$0028.
                const auto read_word = [&](unsigned at) {
                    return static_cast<unsigned>(*unequal.read_dos_owned_byte(cs, at))
                        | (static_cast<unsigned>(*unequal.read_dos_owned_byte(cs, at + 1U)) << 8U);
                };
                assert(read_word(0xada4) == 0x03cf && read_word(0xada8) == 0x0f00
                    && read_word(0xadaa) == 0x28);
                const std::array<unsigned, 8> expected{0x4ec, 0x262, 0x2c9, 0x2ca,
                    0x141, 0x200, 0, 0x141};
                for (unsigned i = 0; i < expected.size(); ++i) assert(read_word(0xad94U + 2U * i) == expected[i]);
                assert(read_word(0x3ec9) == 0);
                // $3ff4's type-four rounding and the direction-nine sentinel.
                const auto sentinel = millennium_dos_direction_distance(game, unequal, cs, pool, 0x1050, 2, 9, 4);
                const std::array<unsigned, 8> sentinel_work{0xa1, 0x100, 0xa1, 0x1ae,
                    0x1ae, 0x8000, 0, 0x1ae};
                assert(sentinel && sentinel->distance == 0x17d && sentinel->multiply_scratch == 0);
                for (unsigned i = 0; i < sentinel_work.size(); ++i) assert(sentinel->work[i] == sentinel_work[i]);
                {
                    // Follow the returned direction through movement, arrival
                    // and the next scan's $c462 resource delivery.
                    auto delivery = unequal;
                    setup = {"test-object-delivery-source", true, {}};
                    for (const auto& [start, count] : {std::pair{0xb2fbU, 0x95U},
                             {0xb399U, 2U}, {0xb3b2U, 0x69U}, {0xb41bU, 0x2bU},
                             {0xbcf4U, 0x38U}, {0xbcc5U, 0x2fU}, {0xbd2cU, 0x19U},
                             {0xbd75U, 0x35U}, {0xbde4U, 0x15U}})
                        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
                    word(0xb28e, 0); word(0xb28c, 0xffff); word(0xda33, 0);
                    put(cs, 0xdb18, 0); put(cs, 0xdb25, 0); put(cs, 0xdb42, 1); put(pool, 0x109b, 0x80);
                    word(0xbcbb, 0xbde4); put(cs, 0xdad6, 0); put(cs, 0xdad7, 0); put(cs, 0xda41, 0);
                    for (unsigned i = 0; i < 0x2a; ++i) put(cs, 0xda6fU + i, static_cast<std::uint8_t>(i));
                    for (unsigned i = 0; i < 15; ++i) {
                        word(0x130aU + 2U * i, i == 2 ? 65530 : 49000);
                        put(pool, 0x1072U + 2U * i, 0xd0);
                        put(pool, 0x1073U + 2U * i, 0x07); // 2000 units
                    }
                    assert(delivery.apply(setup).accepted);
                    const auto scan = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(scan.accepted && scan.checkpoint.next_instruction == 0xb2fb);
                    const auto arrival = advance_millennium_dos_object_movement(game, delivery, scan.checkpoint);
                    assert(arrival.accepted && arrival.checkpoint.next_instruction == 0xb371);
                    const auto arrived = advance_millennium_dos_object_arrival(game, delivery, arrival.checkpoint);
                    assert(arrived.accepted && delivery.apply(arrived.effects).accepted);
                    const auto sound = return_millennium_dos_object_arrival_sound(game, delivery, arrived.checkpoint);
                    assert(sound.accepted && delivery.apply(sound.effects).accepted);
                    const auto unload = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(unload.accepted && unload.checkpoint.next_target == 0xb72b
                        && unload.checkpoint.next_instruction == 0xc4a5 && delivery.apply(unload.effects).accepted);
                    const auto delivery_word = [&](std::uint16_t seg, unsigned at) {
                        return static_cast<unsigned>(*delivery.read_dos_owned_byte(seg, at))
                            | (static_cast<unsigned>(*delivery.read_dos_owned_byte(seg, at + 1U)) << 8U);
                    };
                    assert(delivery_word(cs, 0x130a) == 50000 && delivery_word(cs, 0x130e) == 1994);
                    for (unsigned i = 0; i < 15; ++i) assert(delivery_word(pool, 0x1072U + 2U * i) == 0);
                    const auto outbound = return_millennium_dos_object_activity_direction(game, delivery, unload.checkpoint);
                    assert(outbound.accepted && delivery.apply(outbound.effects).accepted);
                    const auto travel = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(travel.accepted && travel.checkpoint.next_instruction == 0xb2fb);
                    const auto destination = advance_millennium_dos_object_movement(game, delivery, travel.checkpoint);
                    assert(destination.accepted && destination.checkpoint.next_instruction == 0xb371);
                    const auto landed = advance_millennium_dos_object_arrival(game, delivery, destination.checkpoint);
                    assert(landed.accepted && delivery.apply(landed.effects).accepted);
                    const auto cue = return_millennium_dos_object_arrival_sound(game, delivery, landed.checkpoint);
                    assert(cue.accepted && delivery.apply(cue.effects).accepted);
                    const auto load = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(load.accepted && load.checkpoint.next_instruction == 0xb2f8
                        && !load.checkpoint.next_target && delivery.apply(load.effects).accepted);
                    assert(delivery_word(pool, 0x1066) == 250
                        && delivery.read_dos_owned_byte(pool, 0x109b) == 0);
                    for (unsigned i = 0; i < 14; ++i)
                        assert(delivery.read_dos_owned_byte(pool, 0x107aU + i) == game[0xc16dU + i]);
                    assert(delivery_word(pool, 0x108c) == static_cast<unsigned>(game[0xc17b])
                        + (static_cast<unsigned>(game[0xc17c]) << 8U));
                    const auto return_trip = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(return_trip.accepted && return_trip.checkpoint.next_instruction == 0xc4f3
                        && return_trip.checkpoint.next_target == 0xb72b && delivery.apply(return_trip.effects).accepted);
                    const auto heading_home = return_millennium_dos_object_activity_direction(
                        game, delivery, return_trip.checkpoint);
                    assert(heading_home.accepted && delivery.apply(heading_home.effects).accepted);
                    const auto homeward = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(homeward.accepted && homeward.checkpoint.next_instruction == 0xb2fb);
                    const auto home = advance_millennium_dos_object_movement(game, delivery, homeward.checkpoint);
                    assert(home.accepted && home.checkpoint.next_instruction == 0xb371);
                    const auto docked = advance_millennium_dos_object_arrival(game, delivery, home.checkpoint);
                    assert(docked.accepted && delivery.apply(docked.effects).accepted);
                    const auto dock_sound = return_millennium_dos_object_arrival_sound(game, delivery, docked.checkpoint);
                    assert(dock_sound.accepted && delivery.apply(dock_sound.effects).accepted);
                    std::array<unsigned, 15> expected_totals{};
                    for (unsigned i = 0; i < expected_totals.size(); ++i) {
                        const auto sum = (delivery_word(cs, 0x130aU + 2U * i)
                            + delivery_word(pool, 0x1072U + 2U * i)) & 0xffffU;
                        expected_totals[i] = sum >= 50001 ? 50000 : sum;
                    }
                    const auto delivered = advance_millennium_dos_live_object_scan(game, delivery, scan_request);
                    assert(delivered.accepted && delivered.checkpoint.next_instruction == 0xc4a5
                        && delivery.apply(delivered.effects).accepted);
                    for (unsigned i = 0; i < expected_totals.size(); ++i)
                        assert(delivery_word(cs, 0x130aU + 2U * i) == expected_totals[i]
                            && delivery_word(pool, 0x1072U + 2U * i) == 0);
                }
            }
        }
        setup = {"test-object-scan-movement", true, {}};
        put(pool, 0x1060, 4);
        assert(scan_memory.apply(setup).accepted);
        active_scan = scan_millennium_dos_first_object(game, scan_memory, scan_request);
        const auto movement = advance_millennium_dos_object_scan(game, scan_memory, scan_request, active_scan);
        assert(movement.accepted && movement.checkpoint.next_instruction == 0xb2fb && movement.ax == 4);
        const auto live_movement = advance_millennium_dos_live_object_scan(game, scan_memory, scan_request);
        assert(live_movement.accepted && live_movement.checkpoint.research_timer_phase == 7
            && live_movement.checkpoint.next_instruction == 0xb2fb && live_movement.checkpoint.ax == 4);
        setup = {"test-object-movement-source", true, {}};
        for (const auto& [start, count] : {std::pair{0xb2fbU, 0x95U}, {0xb399U, 2U},
                 {0xb3b2U, 0x69U}, {0xb41bU, 0x2bU}, {0xbcf4U, 0x38U}, {0xbcc5U, 0x2fU},
                 {0xbd2cU, 0x19U}, {0xbd75U, 0x35U}, {0xbde4U, 0x15U}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
        word(0xb28e, 1); word(0xb28c, 0); put(cs, 0xdb18, 0); word(0xda33, 0);
        put(pool, 0x105f, 0);
        word(0xbcbb, 0xbde4); put(cs, 0xdad6, 0); put(cs, 0xdad7, 0);
        for (unsigned i = 0; i < 0x2a; ++i) put(cs, 0xda6fU + i, static_cast<std::uint8_t>(i));
        for (unsigned i = 0; i < 10; ++i) put(pool, 0x1051U + i, static_cast<std::uint8_t>(0x40U + i));
        assert(scan_memory.apply(setup).accepted);
        const auto moved = advance_millennium_dos_object_movement(game, scan_memory, live_movement.checkpoint);
        assert(moved.accepted && moved.checkpoint.next_instruction == 0xb38c);
        auto moved_memory = scan_memory;
        assert(moved_memory.apply(moved.effects).accepted);
        assert(moved_memory.read_dos_owned_byte(pool, 0x1060) == 3);
        const auto next = resume_millennium_dos_object_scan(game, moved_memory, moved.checkpoint);
        assert(next.accepted && next.checkpoint.next_instruction == 0x7be2);
        {
            auto removal = scan_memory;
            setup = {"test-object-removal", true, {}};
            for (const auto& [start, count] : {std::pair{0x9549U, 0x31U}, {0xbcb9U, 2U},
                     {0xbdddU, 7U}, {0xbcc5U, 0x2fU}, {0xbd2cU, 0x19U}, {0xbd75U, 0x35U}})
                for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
            word(0x0112, 4); word(0xda27, 2);
            put(cs, 0x93bb, 0x40); put(cs, 0xdb18, 0);
            for (unsigned i = 0; i < 0x50; ++i)
                put(pool, 0x54U + i, i == 0 ? 1 : i == 0x0f ? 0x0c : i == 0x10 ? 4 : i == 0x20 ? 0x42 : 0);
            assert(removal.apply(setup).accepted);
            auto request = live_movement.checkpoint; request.si = 0x54; request.ax = 4;
            const auto removed = advance_millennium_dos_object_movement(game, removal, request);
            assert(removed.accepted && removed.checkpoint.next_instruction == 0xb339
                && removed.checkpoint.next_target == 0xbcf4 && removed.checkpoint.ax == 6);
            assert(removal.apply(removed.effects).accepted);
            assert(removal.read_dos_owned_byte(pool, 0x54) == 0
                && removal.read_dos_owned_byte(cs, 0x93bb) == 0
                && removal.read_dos_owned_byte(cs, 0xda27) == 1
                && removal.read_dos_owned_byte(cs, 0xdb18) == 1);
            const auto queued = return_millennium_dos_object_arrival_sound(game, removal, removed.checkpoint);
            assert(queued.accepted && queued.checkpoint.next_instruction == 0xb2f8);
            assert(removal.apply(queued.effects).accepted);
            assert(removal.read_dos_owned_byte(cs, 0xda4a) == 0x56
                && removal.read_dos_owned_byte(cs, 0xda4b) == 1);
            auto detached = removed.checkpoint; detached.ax = 7;
            assert(!return_millennium_dos_object_arrival_sound(game, removal, detached).accepted);
        }
        auto detached_movement = live_movement.checkpoint; ++detached_movement.si;
        assert(!advance_millennium_dos_object_movement(game, scan_memory, detached_movement).accepted);
        setup = {"test-object-movement-arrived", true, {}};
        put(pool, 0x1060, 1); put(pool, 0x105f, 0x2e);
        put(pool, 0x106a, 3); put(pool, 0x106b, 0);
        assert(scan_memory.apply(setup).accepted);
        auto arrived = live_movement.checkpoint; arrived.ax = 1;
        const auto arrival = advance_millennium_dos_object_movement(game, scan_memory, arrived);
        assert(arrival.accepted && arrival.checkpoint.next_instruction == 0xb371);
        const auto dispatched = advance_millennium_dos_object_arrival(game, scan_memory, arrival.checkpoint);
        assert(dispatched.accepted && dispatched.checkpoint.next_instruction == 0xb43f
            && dispatched.checkpoint.next_target == 0xbcf4 && dispatched.checkpoint.ax == 0x87);
        auto arrival_memory = scan_memory;
        assert(arrival_memory.apply(dispatched.effects).accepted);
        assert(arrival_memory.read_dos_owned_byte(pool, 0x106a) == 12
            && arrival_memory.read_dos_owned_byte(pool, 0x105e) == 0x2e
            && arrival_memory.read_dos_owned_byte(cs, 0xda33) == 0x50
            && arrival_memory.read_dos_owned_byte(cs, 0xda34) == 0x10);
        const auto sound = return_millennium_dos_object_arrival_sound(game, arrival_memory, dispatched.checkpoint);
        assert(sound.accepted && sound.checkpoint.next_instruction == 0xb38c && !sound.checkpoint.next_target);
        assert(arrival_memory.apply(sound.effects).accepted);
        // The rotating slot at $da82 is copied before the queue shift.
        assert(arrival_memory.read_dos_owned_byte(cs, 0xda88) == 0x40
            && arrival_memory.read_dos_owned_byte(cs, 0xda91) == 0x49
            && arrival_memory.read_dos_owned_byte(cs, 0xda4a) == 0x2e
            && arrival_memory.read_dos_owned_byte(cs, 0xda4b) == 0xff
            && arrival_memory.read_dos_owned_byte(pool, 0x1060) == 0);
        const auto after_arrival = resume_millennium_dos_object_scan(game, arrival_memory, sound.checkpoint);
        assert(after_arrival.accepted && after_arrival.checkpoint.next_instruction == 0x7be2);
        {
            auto ordinary = scan_memory;
            setup = {"test-object-arrival-ordinary", true, {}};
            put(pool, 0x105f, 0x10); put(cs, 0xdb24, 7);
            assert(ordinary.apply(setup).accepted);
            const auto next = advance_millennium_dos_object_arrival(game, ordinary, arrival.checkpoint);
            assert(next.accepted && next.checkpoint.ax == 0x87);
            assert(ordinary.apply(next.effects).accepted);
            assert(ordinary.read_dos_owned_byte(pool, 0x106a) == 6
                && ordinary.read_dos_owned_byte(pool, 0x105e) == 0x10
                && ordinary.read_dos_owned_byte(cs, 0xdb24) == 8);
            const auto queued = return_millennium_dos_object_arrival_sound(game, ordinary, next.checkpoint);
            assert(queued.accepted && ordinary.apply(queued.effects).accepted);
            assert(ordinary.read_dos_owned_byte(cs, 0xda4a) == 0x10);
            assert(resume_millennium_dos_object_scan(game, ordinary, queued.checkpoint).accepted);
            setup = {"test-object-arrival-full-counter", true, {}};
            put(cs, 0xdb24, 8);
            assert(scan_memory.apply(setup).accepted);
            auto full = scan_memory;
            setup = {"test-object-arrival-full-mode", true, {}};
            put(pool, 0x105f, 0x10);
            assert(full.apply(setup).accepted);
            assert(!advance_millennium_dos_object_arrival(game, full, arrival.checkpoint).accepted);
        }
        setup = {"test-object-arrival-unsupported", true, {}};
        put(pool, 0x106a, 4);
        assert(scan_memory.apply(setup).accepted);
        assert(!advance_millennium_dos_object_arrival(game, scan_memory, arrival.checkpoint).accepted);
        setup = {"test-object-scan-detached", true, {}};
        put(pool, 0x1000, 1);
        assert(scan_memory.apply(setup).accepted);
        assert(!scan_millennium_dos_first_object(game, scan_memory, scan_request).accepted);
        scan_request.next_instruction = 0xb2c9;
        assert(!scan_millennium_dos_first_object(game, scan_memory, scan_request).accepted);
    }
}
