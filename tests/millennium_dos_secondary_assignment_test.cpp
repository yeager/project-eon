#include "engine/millennium_dos_secondary_assignment.hpp"
#include "engine/millennium_dos_secondary_assignment_route.hpp"
#include "engine/millennium_dos_secondary_assignment_return.hpp"
#include "engine/millennium_dos_research_panel.hpp"

#include <cassert>

void test_millennium_dos_secondary_assignment(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, row = 0x2aa6;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-secondary-assignment", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9ff1U, 0x93U}, {0x9750U, 8U},
             {0x7fb0U, 0x6fU}, {0x863cU, 0x78U}, {0x7c20U, 0x0cU}, {0x300fU, 0x38U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda1e, 0); put(0xda13, 6); word(0xda20, 0x12cc);
    word(0x9726, 1); word(0x972c, row); word(0x972a, row); word(0x972e, 38);
    put(0x288c, 5); word(0x288e, 0x47); put(0x2894, 3);
    put(0x12e5, 0); word(0x7bfc, 10); put(0x12f7, 0); put(0x12f6, 0);
    word(0x12f0, 0); put(0x1300, 0); put(0x1301, 0); put(0x1306, 0);
    word(0x1308, 0);
    put(0x289c, 0); word(0xdb00, 0); word(0xdb02, 0);
    put(row + 1, 0); word(row + 2, 8); put(row + 4, 0); put(row + 7, 100); put(0xdad8, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint route_prior;
    route_prior.generation = 1; route_prior.game_segment = cs; route_prior.eon_owned = true;
    route_prior.secondary_list_active = true; route_prior.next_instruction = 0x9ff1;
    auto route = route_millennium_dos_secondary_assignment(game, route_prior, memory);
    if (!route.accepted) throw std::runtime_error(route.error);
    assert(route.accepted && route.next_instruction == 0xa025);
    auto stored_memory = memory;
    const auto stored = store_millennium_dos_secondary_assignment(game, route_prior, stored_memory);
    assert(stored.accepted && stored.checkpoint.next_instruction == 0x7fcd);
    assert(stored_memory.apply(stored.effects).accepted);
    assert(stored_memory.read_dos_owned_byte(cs, 0x2894) == 0x43);
    assert(stored_memory.read_dos_owned_byte(cs, 0xdb02) == 1);
    assert(stored_memory.read_dos_owned_byte(cs, 0xdb03) == 2);
    assert(stored_memory.read_dos_owned_byte(cs, 0xdb00) == 8);
    auto successful = stored;
    successful.checkpoint.map_navigation = true;
    const auto panel = prepare_millennium_dos_secondary_assignment_return(game, successful, stored_memory);
    assert(panel.accepted && panel.checkpoint.next_instruction == 0x7fd0
        && panel.checkpoint.next_target == 0x0bd7 && panel.checkpoint.map_research_panel
        && !panel.checkpoint.secondary_list_active && panel.checkpoint.secondary_assignment_return_active);
    // The host must acknowledge cursor hide before requesting the status work.
    auto hidden = panel.checkpoint;
    const auto status = advance_millennium_dos_secondary_assignment_status(game, hidden, stored_memory, 0xbd7);
    if (!status.accepted) throw std::runtime_error(status.error);
    assert(status.accepted && !status.checkpoint.secondary_assignment_return_active && status.checkpoint.next_instruction == 0x7fd9
        && status.checkpoint.next_target == 0x4c89 && status.checkpoint.ax == 7);
    assert(stored_memory.apply(status.effects).accepted);
    assert(stored_memory.read_dos_owned_byte(cs, 0x12de) == 10);
    assert(stored_memory.read_dos_owned_byte(cs, 0x12e0) == 7);
    {
        // A selected completed-list row reaches the same status service as
        // a newly assigned row. The cursor return must calculate before the
        // outline request; the graphics service has not yet been called.
        auto selected_memory = stored_memory;
        auto selected = panel.checkpoint;
        selected.ax = 0;
        setup = {"test-secondary-selected-status-source", true, {}};
        put(0x12e5, 0); word(0x7bfc, 10);
        assert(selected_memory.apply(setup).accepted);
        const auto calculated = advance_millennium_dos_secondary_assignment_status(
            game, selected, selected_memory, 0xbd7);
        assert(calculated.accepted && calculated.checkpoint.next_instruction == 0x7fd9
            && calculated.checkpoint.next_target == 0x4c89 && calculated.checkpoint.ax == 7);
        assert(!calculated.checkpoint.secondary_assignment_return_active);
        assert(selected_memory.apply(calculated.effects).accepted);
        MillenniumDosResearchPanelCall previous;
        previous.accepted = true; previous.target = 0x4c89;
        previous.argument = 7; previous.return_instruction = 0x7fd9;
        const auto redraw = advance_millennium_dos_research_panel(
            game, selected_memory, cs, previous, 0x4c89, 0x7fd9);
        assert(redraw.accepted && redraw.target == 0x06a6 && redraw.argument == 0x1615
            && redraw.return_instruction == 0x7fea && redraw.count == 14);
        selected.next_target = 0;
        assert(!advance_millennium_dos_secondary_assignment_status(game, selected, selected_memory, 0xbd7).accepted);
    }
    {
        auto indexed = stored_memory;
        setup = {"test-secondary-assignment-indexed-energy", true, {}};
        put(0x12e5, 1); word(0x12e2, 0x100); word(0x7bfe,
            static_cast<std::uint16_t>(game[0x7afe] | (static_cast<unsigned>(game[0x7aff]) << 8U)));
        assert(indexed.apply(setup).accepted);
        const auto expected = plan_millennium_dos_energy_source_calculation(game, indexed, cs, 0x863c);
        const auto actual = advance_millennium_dos_secondary_assignment_status(game, hidden, indexed, 0xbd7);
        assert(expected.accepted && actual.accepted && indexed.apply(actual.effects).accepted);
        for (const auto& write : expected.writes) {
            assert(indexed.read_dos_owned_byte(cs, write.offset) == static_cast<std::uint8_t>(write.value));
            if (write.word) assert(indexed.read_dos_owned_byte(cs, write.offset + 1U)
                == static_cast<std::uint8_t>(write.value >> 8U));
        }
    }
    hidden.next_target = 0;
    assert(!advance_millennium_dos_secondary_assignment_status(game, hidden, stored_memory, 0xbd7).accepted);
    setup = {"test-secondary-assignment-route", true, {}};
    put(row + 7, 99); assert(memory.apply(setup).accepted);
    route = route_millennium_dos_secondary_assignment(game, route_prior, memory);
    assert(route.accepted && route.next_instruction == 0xa04e && route.message == 0x16b);
    assert(!store_millennium_dos_secondary_assignment(game, route_prior, memory).accepted);
    setup = {"test-secondary-assignment-route-busy", true, {}};
    put(row + 7, 100); put(0xdad8, 1); assert(memory.apply(setup).accepted);
    route = route_millennium_dos_secondary_assignment(game, route_prior, memory);
    assert(route.accepted && route.next_instruction == 0xa053 && route.message == 0x16d);
    setup = {"test-secondary-assignment-route-kind", true, {}};
    put(0xdad8, 0); put(row + 1, 0x80); assert(memory.apply(setup).accepted);
    route = route_millennium_dos_secondary_assignment(game, route_prior, memory);
    assert(route.accepted && route.next_instruction == 0xa058 && route.message == 0x16f);
    setup = {"test-secondary-assignment-route-restore", true, {}};
    put(row + 1, 0); assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.secondary_list_active = true; prior.next_instruction = 0x9ff1;
    auto result = assign_millennium_dos_secondary_production(game, prior, memory);
    assert(result.accepted && result.checkpoint.next_instruction == 0x7fcd);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x2894) == 0x43);
    assert(memory.read_dos_owned_byte(cs, 0xdb02) == 1 && memory.read_dos_owned_byte(cs, 0xdb03) == 2);
    assert(memory.read_dos_owned_byte(cs, 0xdb00) == 8);
    {
        auto empty = memory;
        setup = {"test-secondary-empty-selection", true, {}};
        word(0x9726, 0); word(0x1300, 0xabcd); word(0x1302, 0x1234);
        put(0x1306, 77); word(0x1308, 0x3456);
        assert(empty.apply(setup).accepted);
        const auto cleared = clear_millennium_dos_secondary_assignment(game, prior, empty);
        assert(cleared.accepted && cleared.checkpoint.secondary_assignment_return_active
            && cleared.checkpoint.next_instruction == 0x7fd0 && cleared.checkpoint.next_target == 0x0bd7);
        assert(empty.apply(cleared.effects).accepted);
        for (unsigned at : {0x1300U, 0x1301U, 0x1302U, 0x1303U, 0x1306U, 0x1308U, 0x1309U})
            assert(empty.read_dos_owned_byte(cs, at) == 0);
    }
    setup = {"test-secondary-assignment-busy", true, {}};
    word(row + 2U, 0x11); put(0xdae1, 1);
    word(0xda2e, 0x1234);
    word(0x1300, 0xabcd); word(0x1302, 0x42);
    put(0x1306, 12); word(0x1308, 0x1234);
    assert(memory.apply(setup).accepted);
    assert(!assign_millennium_dos_secondary_production(game, prior, memory).accepted);
    const auto warning = prepare_millennium_dos_secondary_assignment_warning(game, prior, memory);
    assert(warning.call.accepted && warning.call.ax == 0x16d && warning.call.dx == 0x11
        && warning.call.next_instruction == 0xa067 && warning.saved_dx == 0x1234);
    assert(memory.apply(warning.call.effects).accepted);
    const auto returned = finish_millennium_dos_secondary_assignment_warning(memory, 1, cs, warning.saved_dx);
    assert(returned.accepted && memory.apply(returned.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda2e) == 0x34);
    assert(memory.read_dos_owned_byte(cs, 0x1300) == 0 && memory.read_dos_owned_byte(cs, 0x1306) == 0);
    prior.next_instruction = 0x9f1d;
    assert(!assign_millennium_dos_secondary_production(game, prior, memory).accepted);
}
