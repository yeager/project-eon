#include "engine/millennium_dos_research_panel_coordinator.hpp"
#include "engine/millennium_dos_research_panel_graphics.hpp"

void test_millennium_dos_research_panel(std::span<const std::uint8_t> game);

#include <cassert>
#include <stdexcept>
#include <string>

// Controlled service receipts exercise orchestration, not graphics or sound.
void test_millennium_dos_research_panel_coordinator(std::span<const std::uint8_t> game) {
    test_millennium_dos_research_panel(game);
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
void test_millennium_dos_research_panel(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-panel-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7fb0U, 0x6fU}, {0x863cU, 0x78U},
             {0x7c20U, 0x0cU}, {0x300fU, 0x38U}, {0x7bfcU, 2U},
             {0x801fU, 0x12bU}, {0x7c68U, 0xaaU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75a8, 7); put(0x75a6, 0x0f); put(0x75a7, 0x30);
    put(0x75a9, 0xa6); put(0x75aa, 0xb0); put(0x75ab, 0x7f);
    put(0xda13, 0); put(0xda1e, 0); put(0x07d8, 0);
    put(0xda20, 0xcc); put(0xda21, 0x12);
    put(0x12e5, 0); put(0x7c12, 0x16);
    put(0x12f7, 0); put(0x1306, 0); put(0x1308, 0); put(0x1309, 0);
    put(0x1300, 0); put(0x1301, 0); put(0x1302, 1); put(0x1303, 0);
    put(0x12fa, 1); put(0x12fb, 0); put(0x12ff, 100);
    put(0x2822, 0); put(0x2823, 100); put(0x281e, 0x40); put(0x281f, 0);
    put(0x2820, 3); put(0x2821, 0);
    assert(memory.apply(setup).accepted);
    assert(!begin_millennium_dos_research_panel(game, memory, cs, 0x7fb0, 0).accepted);
    auto call = begin_millennium_dos_research_panel(game, memory, cs, 0x7fb0, 0x76e9);
    assert(call.accepted && call.target == 0x5b1f);
    const auto advance = [&](std::uint16_t target, std::uint16_t instruction) {
        auto next = advance_millennium_dos_research_panel(game, memory, cs, call, target, instruction);
        assert(next.accepted);
        if (!next.effects.effects.empty()) assert(memory.apply(next.effects).accepted);
        call = std::move(next);
    };
    advance(0x5b1f, 0x7fb6);
    assert(call.target == 0x0666 && call.argument == 0xd6);
    assert(memory.read_dos_owned_byte(cs, 0x75a8) == 2);
    assert(!advance_millennium_dos_research_panel(game, memory, cs, call, 0x5b1f, 0x7fc7).accepted);
    advance(0x0666, 0x7fc7);
    assert(call.target == 0xd0c9);
    advance(0xd0c9, 0x7fcd);
    setup = {"test-research-panel-return-from-list", true, {}};
    put(0xda13, 6);
    assert(memory.apply(setup).accepted);
    advance(0x0bd7, 0x7fd0);
    assert(call.target == 0x4c89);
    advance(0x4c89, 0x7fd9);
    assert(call.target == 0x06a6 && call.count == 14);
    advance(0x06a6, 0x7fea); advance(0x05e9, 0x7ff0);
    assert(call.target == 0x0666 && call.argument == 0x40 && call.return_instruction == 0x801f);
    assert(memory.read_dos_owned_byte(cs, 0x7bfa) == 4);
    auto body = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0x40);
    const auto body_advance = [&](std::uint16_t target, std::uint16_t instruction, std::uint16_t arg) {
        body = advance_millennium_dos_research_panel_body(game, memory, cs, target, instruction, arg);
        assert(body.accepted);
        if (!body.effects.effects.empty()) assert(memory.apply(body.effects).accepted);
    };
    assert(body.accepted && body.target == 0x4d2c);
    body_advance(0x4d2c, 0x8032, 0x13);
    body_advance(0x073c, 0x8038, 0x0a17);
    body_advance(0x0666, 0x803e, 0x100);
    assert(body.target == 0x7c68 && body.source == 0x2824 && body.count == 6);
    assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x7c68, 0x8055, 0x0b17).accepted);
    // Controlled result from the independently serviced resource check.
    setup = {"test-research-panel-insufficient", true, {}};
    put(0x7c65, 1);
    assert(memory.apply(setup).accepted);
    body_advance(0x7c68, 0x8055, 0x0b17);
    body_advance(0x05e9, 0x80b1, 0x7c12);
    body_advance(0x06f6, 0x80b5, 0);
    body_advance(0x073c, 0x80bb, 0x1815);
    body_advance(0x06e2, 0x80c1, 0);
    assert(body.target == 0x0666 && body.argument == 0x121);
    body_advance(0x0666, 0x8118, 0x121);
    assert(body.argument == 0x123);
    body_advance(0x0666, 0x811f, 0x123);
    body_advance(0x0b76, 0x8142, 3);
    body_advance(0x0bdf, 0x76e9, 0);
    assert(body.target == 0 && body.return_instruction == 0x76e9);

    // An empty second slot selects $bf and skips $4d2c/$7c68.
    setup = {"test-research-panel-empty-slot", true, {}};
    put(0x1302, 0); put(0x1303, 0); put(0x1300, 0); put(0x1301, 0);
    put(0x12dc, 3); put(0x12dd, 0);
    assert(memory.apply(setup).accepted);
    body = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0xbf);
    assert(body.accepted && body.target == 0x05e9 && body.return_instruction == 0x80b1);
    body_advance(0x05e9, 0x80b1, 0x7c12);
    body_advance(0x06f6, 0x80b5, 0);
    body_advance(0x073c, 0x80bb, 0x1815);
    body_advance(0x06e2, 0x80c1, 0);
    assert(memory.read_dos_owned_byte(cs, 0x1300) == 1
        && memory.read_dos_owned_byte(cs, 0x1301) == 7);
    body_advance(0x0666, 0x8118, 0x121);
    assert(body.target == 0x0666 && body.argument == 0x128);
    body_advance(0x0666, 0x811f, 0x128);
    assert(body.target == 0x0b76);

    setup = {"test-research-panel-idle-workers", true, {}};
    put(0x1300, 0); put(0x1301, 0); put(0x1306, 0);
    put(0x12dc, 7); put(0x12dd, 0); put(0x1308, 0); put(0x1309, 0);
    assert(memory.apply(setup).accepted);
    body = advance_millennium_dos_research_panel_body(game, memory, cs, 0x06e2, 0x80c1,
        *memory.read_dos_owned_byte(cs, 0x1308));
    assert(body.accepted && body.target == 0x0666 && body.argument == 0x129 && body.return_instruction == 0x8107);

    // $8142 leaves the secondary table installed. A new map selection can
    // reopen the panel, and an active project goes straight to $809a.
    setup = {"test-research-panel-reopen", true, {}};
    put(0x75a8, 2); put(0x75a6, 0x2f); put(0x75a7, 0x31);
    put(0x75a9, 0xa6); put(0x75aa, 0xb0); put(0x75ab, 0x7f);
    put(0x1302, 1); put(0x1303, 0); put(0x1306, 10); put(0x2822, 10);
    assert(memory.apply(setup).accepted);
    assert(begin_millennium_dos_research_panel(game, memory, cs, 0x7fb0, 0x76e9).accepted);
    body = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0x40);
    assert(body.accepted && body.target == 0x05e9 && body.return_instruction == 0x80b1);
    assert(memory.apply(body.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x1306) == 10);
    setup = {"test-research-panel-reopen-mismatch", true, {}};
    put(0x2822, 9);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0x40).accepted);
    setup = {"test-research-panel-reopen-status", true, {}};
    put(0x2822, 10); put(0x1300, 0); put(0x1301, 0);
    put(0x12dc, 7); put(0x12dd, 0); put(0x1308, 0); put(0x1309, 0);
    assert(memory.apply(setup).accepted);
    body = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0x40);
    assert(body.accepted && body.target == 0x05e9);
    assert(memory.apply(body.effects).accepted);
    body_advance(0x05e9, 0x80b1, 0x7c12);
    assert(body.target == 0x06f6 && body.argument == 10);
    body_advance(0x06f6, 0x80b5, 10);
    body_advance(0x073c, 0x80bb, 0x1815);
    body_advance(0x06e2, 0x80c1, 0);
    assert(body.target == 0x0666 && body.argument == 0x120);
    body_advance(0x0666, 0x8107, 0x120);
    body_advance(0x5a9c, 0x810b, 0);
    body_advance(0x0b76, 0x8142, 3);
    assert(body.target == 0x0bdf && memory.read_dos_owned_byte(cs, 0x1306) == 10);

    // A warning return can leave the secondary selector installed. $7fb0
    // does not test it, and $8025/$8056 test progress for nonzero.
    for (const std::uint8_t progress : {1, 42, 99, 100}) {
        setup = {"test-research-panel-reopen-progress-" + std::to_string(progress), true, {}};
        put(0xda13, 6); put(0x1306, progress); put(0x2822, progress);
        put(0x75a8, 2); put(0x75a6, 0x2f); put(0x75a7, 0x31);
        put(0x75a9, 0xa6); put(0x75aa, 0xb0); put(0x75ab, 0x7f);
        assert(memory.apply(setup).accepted);
        assert(begin_millennium_dos_research_panel(game, memory, cs, 0x7fb0, 0x76e9).accepted);
        const auto reopened = advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0x40);
        assert(reopened.accepted && reopened.target == 0x05e9 && reopened.return_instruction == 0x80b1);
        setup = {"test-research-panel-reopen-progress-detached-" + std::to_string(progress), true, {}};
        put(0x2822, static_cast<std::uint8_t>(progress - 1));
        assert(memory.apply(setup).accepted);
        assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x0666, 0x801f, 0x40).accepted);
    }
    setup = {"test-research-progress-gx", true, {}};
    for (unsigned i = 0; i < 0x1e; ++i) put(0x811fU + i, game[0x801fU + i]);
    for (unsigned i = 0; i < 27; ++i) put(0x5b1fU + i, game[0x5a1fU + i]);
    put(0x105c, 180); put(0x105d, 0); put(0x1300, 0); put(0x1306, 42); put(0x2822, 42);
    assert(memory.apply(setup).accepted);
    const auto progress_call = advance_millennium_dos_research_panel_body(game, memory, cs, 0x5a9c, 0x810b, 0);
    assert(progress_call.accepted && progress_call.target == 0x5b1f
        && progress_call.argument == 0x6f && progress_call.return_instruction == 0x813d);
    MillenniumDosResearchPanelCheckpoint progress_panel{MillenniumDosResearchPanelPhase::body, cs, 1,
        {0x5b1f, 0x6f, 0x813d, 0, 0, 1, memory.revision()}};
    const auto index = prepare_millennium_dos_research_progress_gx(game, memory, progress_panel);
    assert(index.accepted && index.checkpoint.index == 0x6f && index.checkpoint.scaled_offset == 0x29a);
    const auto shared_index = prepare_millennium_dos_research_panel_gx(game, memory, progress_panel);
    assert(shared_index.accepted && shared_index.checkpoint.index == 0x6f);
    assert(advance_millennium_dos_research_panel_body(game, memory, cs, 0x5b1f, 0x813d, 0x6f).target == 0x0b76);
    progress_panel.request.argument = 0x6e;
    assert(!prepare_millennium_dos_research_progress_gx(game, memory, progress_panel).accepted);
}
