#include "engine/millennium_dos_research_resource_debit.hpp"
#include "engine/millennium_dos_research_panel_body.hpp"
#include "engine/millennium_dos_research_debit_animation.hpp"
#include "engine/millennium_dos_research_panel_coordinator.hpp"

#include <cassert>

void test_millennium_dos_research_resource_debit(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-debit-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x801fU, 0x12bU}, {0x7c68U, 0xaaU},
             {0x7c20U, 0x0cU}, {0x7d12U, 0x4eU}, {0x7f9bU, 0x15U},
             {0x0124U, 13U}, {0x4bf7U, 0x70U}, {0x863cU, 0x78U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, W::byte, game[start - 0x100U + i]);
    // The fifth canonical project is kind five and has six masked costs.
    constexpr unsigned project = 1U + 4U * 0x1cU;
    for (unsigned i = 0; i < 0x1c; ++i)
        put(0x281cU + 4U * 0x1cU + i, W::byte, game[0x281cU + 4U * 0x1cU + i - 0x100U]);
    put(0x1302, W::word, project); put(0x1306, W::byte, 0);
    put(0xda20, W::word, 0x12cc); put(0xda13, W::byte, 0); put(0x7c65, W::byte, 0);
    put(0x07d8, W::byte, 0);
    for (unsigned i = 0; i < 16; ++i) put(0x130aU + 2U * i, W::word, 2000);
    assert(memory.apply(setup).accepted);
    const auto debit = [&] {
        return debit_millennium_dos_research_resources(game, memory, 1, cs, 0x7c68, 0x8055, 0x0b17);
    };
    auto result = debit();
    assert(result.accepted && result.next_instruction == 0x807f && result.next_target == 0x7f9b);
    assert(!begin_millennium_dos_research_debit_animation(game, memory, 1, cs, result).accepted);
    auto shortage = memory;
    assert(memory.apply(result.effects).accepted);
    const auto animation = begin_millennium_dos_research_debit_animation(game, memory, 1, cs, result);
    assert(animation.accepted && animation.request.target == 0x0666
        && animation.request.argument == 0x012c && animation.request.return_instruction == 0x7fa1);
    const auto graphic = advance_millennium_dos_research_panel_body(game, memory, cs, 0x7c68, 0x8055, 0x0b17);
    assert(graphic.accepted && graphic.target == 0x0666 && graphic.argument == 0x012c
        && graphic.return_instruction == 0x7fa1 && graphic.effects.effects.empty());
    {
        auto status_memory = memory;
        setup = {"research-panel-status-fixture", true, {}};
        put(0x1300, W::word, 0); put(0x1308, W::word, 100); put(0x12dc, W::word, 7);
        assert(status_memory.apply(setup).accepted);
        MillenniumDosResearchPanelCheckpoint prior{MillenniumDosResearchPanelPhase::body, cs, 1,
            {0, 0, 0x809a, 0, 0, 1, status_memory.revision()}};
        auto resumed = advance_millennium_dos_research_panel_after_debit_animation(game, status_memory, prior);
        assert(resumed.accepted && resumed.memory && resumed.checkpoint.request.target == 0x05e9
            && resumed.checkpoint.request.return_instruction == 0x80b1);
        auto q = resumed.checkpoint.request;
        auto step = advance_millennium_dos_research_panel_sequence(game, *resumed.memory, resumed.checkpoint, q);
        assert(step.accepted && step.checkpoint.request.target == 0x06f6 && step.checkpoint.request.argument == 10);
        q = step.checkpoint.request;
        step = advance_millennium_dos_research_panel_sequence(game, *step.memory, step.checkpoint, q);
        assert(step.accepted && step.checkpoint.request.target == 0x073c);
        q = step.checkpoint.request;
        step = advance_millennium_dos_research_panel_sequence(game, *step.memory, step.checkpoint, q);
        assert(step.accepted && step.checkpoint.request.target == 0x06e2 && step.checkpoint.request.argument == 100);
        q = step.checkpoint.request;
        step = advance_millennium_dos_research_panel_sequence(game, *step.memory, step.checkpoint, q);
        assert(step.accepted && step.checkpoint.request.target == 0x0666 && step.checkpoint.request.argument == 0x120);
        auto detached = prior;
        ++detached.request.memory_revision;
        assert(!advance_millennium_dos_research_panel_after_debit_animation(game, status_memory, detached).accepted);
    }
    setup = {"research-panel-shortage", true, {}};
    put(0x7c65, W::byte, 1);
    assert(shortage.apply(setup).accepted);
    const auto failed = advance_millennium_dos_research_panel_body(game, shortage, cs, 0x7c68, 0x8055, 0x0b17);
    assert(failed.accepted && failed.target == 0x05e9 && failed.argument == 0x7c12
        && failed.return_instruction == 0x80b1);
    const auto word = [&](unsigned at) {
        const auto lo = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at + 1));
        assert(lo && hi);
        return static_cast<unsigned>(*lo | (*hi << 8U));
    };
    constexpr std::array<unsigned, 6> columns{1, 6, 7, 8, 9, 13};
    constexpr std::array<unsigned, 6> costs{100, 1100, 700, 100, 400, 100};
    for (unsigned i = 0; i < columns.size(); ++i)
        assert(word(0x130aU + 2U * columns[i]) == 2000U - costs[i]);
    assert(word(0x130a) == 2000 && memory.read_dos_owned_byte(cs, 0x7c64) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x1306) == 10
        && memory.read_dos_owned_byte(cs, 0x281cU + 4U * 0x1cU + 6U) == 10);
    setup = {"research-debit-rejected-shortage", true, {}};
    put(0x7c65, W::byte, 1);
    assert(memory.apply(setup).accepted && !debit().accepted);
    setup = {"research-debit-rejected-code", true, {}};
    put(0x7c65, W::byte, 0); put(0x7d12, W::byte, 0);
    assert(memory.apply(setup).accepted && !debit().accepted);
    assert(!debit_millennium_dos_research_resources(game, memory, 0, cs, 0x7c68, 0x8055, 0x0b17).accepted);
}
