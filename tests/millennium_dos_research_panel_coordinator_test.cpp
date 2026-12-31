#include "engine/millennium_dos_research_panel_coordinator.hpp"
#include "engine/millennium_dos_research_panel_graphics.hpp"
#include "engine/millennium_dos_research_secondary_input.hpp"
#include "engine/millennium_dos_research_completed_list.hpp"
#include "engine/millennium_dos_research_secondary_live_dispatch.hpp"
#include "engine/millennium_dos_research_completed_list_draw.hpp"
#include "engine/millennium_dos_completed_outline_prefix.hpp"
#include "millennium_dos_research_status_sprite_test.hpp"

void test_millennium_dos_research_panel(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_input(std::span<const std::uint8_t> game);
void test_millennium_dos_research_completed_list(std::span<const std::uint8_t> game);

#include <cassert>
#include <stdexcept>
#include <string>

// Controlled service receipts exercise orchestration, not graphics or sound.
void test_millennium_dos_research_panel_coordinator(std::span<const std::uint8_t> game) {
    test_millennium_dos_research_status_sprite(game);
    test_millennium_dos_research_secondary_input(game);
    test_millennium_dos_research_completed_list(game);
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
    assert(body.target == 0x5a9c && body.argument == 4);
    assert(!advance_millennium_dos_research_panel_body(game, memory, cs, 0x5a9c, 0x810b, 4).accepted);
    // Exercise the separate zero-selector return without claiming a draw.
    setup = {"test-research-zero-selector", true, {}};
    put(0x7bfa, 0); put(0x7bfb, 0);
    assert(memory.apply(setup).accepted);
    body_advance(0x0666, 0x8107, 0x120);
    body_advance(0x5a9c, 0x810b, 0);
    body_advance(0x5b1f, 0x813d, 0x6f);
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
    put(0x7bfa, 0); put(0x7bfb, 0);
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
void test_millennium_dos_research_completed_list(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-completed-list-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x9cddU, 0xeeU}, {0x76d7U, 0x19U},
             {0x9cd1U, 10U}, {0x7c12U, 1U}, {0x9730U, 8U}, {0x4d33U, 0x30U},
             {0x4e4fU, 0x27U}, {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x0131U, 13U},
             {0x4a4eU, 12U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75a9, 0x40); put(0x75aa, 0x19); put(0x75ab, 0x9d);
    put(0xda13, 0); put(0xda1e, 0); put(0x07d8, 0);
    for (unsigned i = 0; i < 23; ++i) {
        const unsigned at = 0x281cU + i * 0x1cU;
        const bool complete = i == 0 || i == 9 || i == 22;
        put(at, static_cast<std::uint8_t>(i));
        put(at + 2U, static_cast<std::uint8_t>(i + 1U)); put(at + 3U, 0);
        put(at + 6U, static_cast<std::uint8_t>(i + 10U));
        put(at + 7U, complete ? 100 : 0);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint panel;
    panel.generation = 1; panel.game_segment = cs; panel.eon_owned = true;
    panel.map_navigation = true; panel.map_research_panel = true;
    panel.next_instruction = 0x76e8; panel.next_target = panel.cx = 0x9d19;
    auto detached = panel; detached.cx = 0;
    assert(!enter_millennium_dos_completed_list(game, memory, detached).accepted);
    const auto entry = enter_millennium_dos_completed_list(game, memory, panel);
    assert(entry.accepted && !entry.checkpoint.map_research_panel
        && entry.checkpoint.map_navigation && entry.checkpoint.ax == 0x11
        && entry.checkpoint.next_instruction == 0x9d22);
    assert(!begin_millennium_dos_completed_list(game, memory, 1, cs, 0x9d19, 0).accepted);
    const auto begin = begin_millennium_dos_completed_list(game, memory, 1, cs, 0x9d19, 0x76e9);
    assert(begin.accepted && begin.next_instruction == 0x9d22 && begin.next_target == 0x4d2c);
    assert(memory.apply(begin.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x2aa0) == 3);
    assert(memory.read_dos_owned_byte(cs, 0x2aa2) == 0x80);
    assert(memory.read_dos_owned_byte(cs, 0x2aa3) == 0x40);
    assert(memory.read_dos_owned_byte(cs, 0x2aa4) == 0x02);
    MillenniumDosPostGxSequenceCheckpoint outline;
    outline.generation = 1; outline.game_segment = cs; outline.eon_owned = true;
    outline.map_navigation = true; outline.next_instruction = 0x4d33; outline.ax = 0x11;
    const auto color_call = prepare_millennium_dos_completed_outline(game, outline, memory);
    assert(color_call.accepted && color_call.checkpoint.si == 0x4a4e
        && color_call.checkpoint.ax == 1 && color_call.checkpoint.next_instruction == 0x4d53
        && color_call.checkpoint.next_target == 0x06cf);
    outline.ax = 0x13;
    assert(!prepare_millennium_dos_completed_outline(game, outline, memory).accepted);
    const auto list = prepare_millennium_dos_completed_list(game, memory, 1, cs, begin);
    assert(list.accepted && list.next_instruction == 0x9d71 && memory.apply(list.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x9a22) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x9a3e) == 9);
    assert(memory.read_dos_owned_byte(cs, 0x9a5a) == 22);
    assert(memory.read_dos_owned_byte(cs, 0x9a60) == 32);
    auto draw = begin_millennium_dos_completed_list_draw(game, memory, cs, list);
    assert(draw.accepted && draw.cursor.target == 0x05f7 && memory.apply(draw.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 9);
    assert(!advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0666, 0x9da5).accepted);
    for (unsigned i = 0; i < 3; ++i) {
        draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x05f7, 0x9da5);
        assert(draw.accepted && draw.cursor.target == 0x0666);
        assert(draw.cursor.argument == (i == 0 ? 1 : i == 1 ? 10 : 23));
        draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0666, 0x9da9);
        assert(draw.accepted && memory.apply(draw.effects).accepted);
        if (i < 2) assert(memory.read_dos_owned_byte(cs, 0x7c14) == 10 + i);
    }
    assert(draw.cursor.target == 0x0b76 && memory.read_dos_owned_byte(cs, 0xda1e) == 2);
    draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0b76, 0x9dca);
    assert(draw.accepted && draw.cursor.return_instruction == 0x76ec);
    draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0b76, 0x76ec);
    assert(draw.accepted && draw.cursor.target == 0x0bdf);
    draw = advance_millennium_dos_completed_list_draw(game, memory, draw.cursor, 0x0bdf, 0x76ef);
    assert(draw.accepted && draw.cursor.phase == MillenniumDosCompletedDrawPhase::complete);
    setup = {"test-completed-list-detached-mask", true, {}};
    put(0x2aa2, 0); put(0xda1e, 0);
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_completed_list(game, memory, 1, cs, begin).accepted);
}
void test_millennium_dos_research_secondary_input(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-secondary-input-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7646U, 0x86U}, {0x75c8U, 0x2bU},
             {0x2fbfU, 0x50U}, {0x312fU, 0x10U}, {0x7610U, 0x0aU},
             {0x76cfU, 0x20U}, {0x09faU, 0x51U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x75a8, 2); put(0x75a6, 0x2f); put(0x75a7, 0x31); put(0x75a9, 0);
    put(0xda1e, 0);
    put(0x07da, 40); put(0x07db, 0); put(0x07dc, 62); put(0x07dd, 0);
    assert(memory.apply(setup).accepted);
    assert(!dispatch_millennium_dos_secondary_input(game, memory, cs, 0x7610, MillenniumDosMouseState{40, 62, 1}));
    const auto hit = sample_millennium_dos_secondary_input(game, memory, cs, 0x7646);
    assert(hit.accepted && hit.callback == 0x9d19 && memory.apply(hit.effects).accepted);
    assert(!dispatch_millennium_dos_secondary_input(game, memory, cs, 0x7610, MillenniumDosMouseState{40, 62, 2}));
    assert(dispatch_millennium_dos_secondary_input(game, memory, cs, 0x7610, MillenniumDosMouseState{40, 62, 1}));
    assert(sample_millennium_dos_secondary_input(game, memory, cs, 0x7646).accepted);
    setup = {"test-secondary-input-outside", true, {}};
    put(0x07dc, 9); // The global list has priority at this position.
    assert(memory.apply(setup).accepted);
    assert(!sample_millennium_dos_secondary_input(game, memory, cs, 0x7646).accepted);

    // State two uses $9f03, not the production list's $9fe1. Exercise
    // its actual keyboard polling path without providing a mouse sample.
    NativeRuntimeMemory keyboard_memory;
    NativeRuntimeEffectBatch code{"test-completed-keyboard-code", true, {}};
    for (const auto& [start, count] : {std::pair{0x7601U, 0x0fU}, {0x9f03U, 0x1eU},
             {0x09faU, 0x51U}, {0x0a4bU, 0x98U}})
        for (unsigned i = 0; i < count; ++i)
            code.effects.push_back({code.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    assert(keyboard_memory.apply(code).accepted);
    setup = {"test-completed-keyboard-state", true, {}};
    put(0xda1e, 2); put(0x75b3, 3); put(0x75b4, 0x9f);
    put(0x07d9, 1); put(0x07f9, 1);
    put(0x07e2, 0); put(0x07e3, 0); put(0x07e4, 0x70); put(0x07e5, 2);
    put(0x07e6, 8); put(0x07e7, 0); put(0x07e8, 0xbc); put(0x07e9, 0);
    put(0x07de, 40); put(0x07df, 0); put(0x07e0, 62); put(0x07e1, 0);
    put(0x09f0, 1); put(0x09f1, 0); put(0x2f23, 1); put(0x2f36, 0);
    assert(keyboard_memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.next_instruction = 0x760f;
    prior.next_target = prior.ax = 0x9f03;
    auto detached = prior; detached.next_target = 0x9fe1;
    assert(!dispatch_millennium_dos_research_secondary_live(game, detached, keyboard_memory, std::nullopt).accepted);
    const auto fire = dispatch_millennium_dos_research_secondary_live(game, prior, keyboard_memory, std::nullopt);
    assert(fire.accepted && fire.checkpoint.next_instruction == 0x9f1a
        && fire.checkpoint.next_target == 0x9ebc && keyboard_memory.apply(fire.effects).accepted);
    setup = {"test-completed-keyboard-release", true, {}};
    put(0x2f23, 0); assert(keyboard_memory.apply(setup).accepted);
    const auto idle = dispatch_millennium_dos_research_secondary_live(game, prior, keyboard_memory, std::nullopt);
    assert(idle.accepted && idle.checkpoint.next_instruction == 0xa0d6 && !idle.checkpoint.next_target);
}
