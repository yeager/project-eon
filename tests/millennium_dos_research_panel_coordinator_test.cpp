#include "engine/millennium_dos_research_panel_coordinator.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

// Controlled service receipts exercise orchestration, not graphics or sound.
void test_millennium_dos_research_panel_coordinator(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-panel-coordinator-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7fb0U, 0x6fU}, {0x863cU, 0x78U},
             {0x7c20U, 0x0cU}, {0x300fU, 0x38U}, {0x7bfcU, 2U},
             {0x801fU, 0x12bU}, {0x7c68U, 0xaaU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75a8, 7); put(0x75a6, 0x0f); put(0x75a7, 0x30);
    put(0x75a9, 0xa6); put(0x75aa, 0xb0); put(0x75ab, 0x7f);
    put(0xda13, 0); put(0xda1e, 0); put(0x07d8, 0); put(0xda20, 0xcc); put(0xda21, 0x12);
    put(0x12e5, 0); put(0x7c12, 0x16); put(0x12f7, 0); put(0x1306, 0);
    put(0x1308, 0); put(0x1309, 0); put(0x1300, 0); put(0x1301, 0);
    put(0x1302, 1); put(0x1303, 0);
    put(0x12fa, 1); put(0x12fb, 0); put(0x12ff, 100);
    put(0x2822, 0); put(0x2823, 100);
    put(0x281e, 0x40); put(0x281f, 0); put(0x2820, 3); put(0x2821, 0);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_research_panel_sequence(game, memory, cs, 0, 0x7fb0, 0x76e9).accepted);
    auto step = begin_millennium_dos_research_panel_sequence(game, memory, cs, 1, 0x7fb0, 0x76e9);
    assert(step.accepted && step.memory && step.checkpoint.request.target == 0x5b1f);
    unsigned calls = 0, text_calls = 0, checks = 0;
    while (step.checkpoint.phase != MillenniumDosResearchPanelPhase::complete && calls++ < 32) {
        auto receipt = step.checkpoint.request;
        auto detached = receipt;
        ++detached.generation;
        assert(!advance_millennium_dos_research_panel_sequence(game, *step.memory,
            step.checkpoint, detached).accepted);
        if (receipt.target == 0x0666 && (receipt.argument == 0x100
            || receipt.argument == 0x121 || receipt.argument == 0x123)) ++text_calls;
        if (receipt.target == 0x7c68) {
            ++checks;
            assert(receipt.source == 0x2824 && receipt.count == 6);
            assert(!advance_millennium_dos_research_panel_sequence(game, *step.memory,
                step.checkpoint, receipt).accepted);
            setup = {"test-panel-coordinator-resource-result", true, {}};
            put(0x7c65, 1);
            assert(step.memory->apply(setup).accepted);
        }
        step = advance_millennium_dos_research_panel_sequence(game, *step.memory, step.checkpoint, receipt);
        if (!step.accepted || !step.memory)
            throw std::runtime_error("Panel coordinator fixture failed: target="
                + std::to_string(receipt.target) + " return="
                + std::to_string(receipt.return_instruction) + " argument="
                + std::to_string(receipt.argument) + " " + step.error);
    }
    assert(step.checkpoint.phase == MillenniumDosResearchPanelPhase::complete
        && step.checkpoint.request.return_instruction == 0x76e9 && text_calls == 3 && checks == 1);
    assert(step.memory->read_dos_owned_byte(cs, 0x1300) == 1);
    assert(!advance_millennium_dos_research_panel_sequence(game, *step.memory,
        step.checkpoint, step.checkpoint.request).accepted);
}
