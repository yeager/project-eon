#pragma once

#include "engine/deuteros_amiga_research_project_select_eon.hpp"
#include <cassert>
#include <tuple>

namespace eon::test {
// Inspect the actual descriptor installed by the Research entry. This checks
// source reachability without manufacturing a selector receipt or assuming
// an SDL-to-Amiga coordinate conversion.
inline void check_deuteros_amiga_research_project_reachability(
    std::span<const std::uint8_t> stage) {
    using namespace eon;
    assert(stage.size() == 0x6ca00 && to_hex(sha256(stage)) ==
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03");
    const auto bytes = [stage](std::uint32_t address, std::size_t count) {
        return stage.subspan(address - 0x13000U, count);
    };
    const auto word = [&bytes](std::uint32_t address) {
        const auto b = bytes(address, 2);
        return static_cast<unsigned>(b[0]) * 256U + b[1];
    };
    for (const auto& [address, size, hash] : {
        std::tuple{0x255e6U, 10U, "72f8dfa75f17f3305d532259efe0c55d8ce457a2f9bae84e824d30a82c90b3f4"},
        std::tuple{0x21684U, 14U, "b2021cc233dff6fec659a4b1202268cda320ed1e619baeeaec6ec6fb42fb1bd2"},
        std::tuple{0x2217eU, 12U, "6854e4cda0aa64ed725f4c835f0407e96e1a95bb82e7c43f4d68c65aa2b9f28e"},
        std::tuple{0x22668U, 0x4cU, "232a1faabbb328aaa9253a2e9c31e2c1ca9978994651a6424c100e0ffee8bd09"},
        std::tuple{0x227d6U, 0x34U, "835ccd8680e2b624b59b0ecc7b52fc37ccc4be49744fbb337f1904ce6dfa8df5"},
        std::tuple{0x2138cU, 4U, "a7ab61057e3eddd9170537657b800fa108e29f49156fb6e7980944a0560b30d7"},
        std::tuple{0x2133cU, 4U, "b325465025c51e9631000f7a14e93c98d67c5a7ce1a4be6e6ce578e4ae33acb9"}})
        assert(to_hex(sha256(bytes(address, size))) == hash);
    assert(word(0x21684) == 1 && word(0x2168e) == 0xffff && word(0x21690) == 3);
    const auto left = word(0x21686), right = word(0x21688);
    const auto top = word(0x2168a), bottom = word(0x2168c);
    const auto width = word(0x2217e), height = word(0x22180);
    const auto rows = word(0x22182), dispatch = word(0x22184);
    assert(left == 548 && right == 611 && top == 26 && bottom == 154);
    assert(width == 32 && height == 16 && rows == 8 && dispatch == 55);
    assert(word(0x2138c) == 2 && word(0x2138e) == 0x553e);
    assert(word(0x2133c) == 2 && word(0x2133e) == 0x4e62);
    // $2269e..$226a8 computes a cell, then writes the fixed dispatch
    // index. $227d6 writes that cell to $222a0, a separate value.
    for (unsigned x = left; x < right; ++x)
        for (unsigned y = top; y < bottom; ++y) {
            const auto cell = ((x - left) / width) * height + (y - top) / rows;
            assert(cell < 32 && dispatch != 35);
        }
}

// The caller supplies loaded original code. Only the test's selection,
// resources and prerequisite state are controlled.
inline void check_deuteros_amiga_research_project_select(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    NativeRuntimeEffectBatch seed{"research-project-select-fixture", true, {}};
    const auto add = [&seed](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x2229e, Width::word, 35);
    add(0x22292, Width::longword, 12);
    add(0x222a0, Width::word, 2);
    add(0x19d1e, Width::longword, 0x19dc6);
    add(0x19d16, Width::longword, 0x19d84);
    add(0x19dc6, Width::word, 1);
    add(0x19dc8, Width::byte, 0);
    add(0x19dc9, Width::byte, 0);
    add(0x19dec, Width::byte, 0);
    add(0x19e16, Width::word, 2);
    add(0x197c2, Width::byte, 2);
    add(0x19e7c, Width::byte, 2);
    add(0x19e7d, Width::byte, 0);
    add(0x19e7f, Width::byte, 1);
    add(0x19ea0, Width::word, 0x102);
    for (unsigned i = 0; i < 16; ++i) {
        add(0x19d86 + i * 2, Width::word, 10);
        add(0x19e80 + i * 2, Width::word, 3);
    }
    assert(memory.apply(seed).accepted);
    DeuterosAmigaTitleHitSelectionOutcome selection;
    selection.sequence = 1; selection.map_slot_valid = true;
    selection.selector_index = 35; selection.selector_identity = 12;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
    dispatch.sequence = 1; dispatch.selector_index = 35; dispatch.selector_identity = 12;
    dispatch.action_target = 0x24e62;
    auto insufficient = memory;
    assert(insufficient.apply({"research-project-insufficient", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d86},
        Width::word, NativeRuntimeByteOrder::big_endian, 2}}}).accepted);
    const auto checksum = insufficient.checksum();
    assert(!advance_deuteros_amiga_research_project_select(selection, dispatch, insufficient).accepted
        && insufficient.checksum() == checksum);
    const auto chosen = advance_deuteros_amiga_research_project_select(selection, dispatch, memory);
    assert(chosen.accepted && !chosen.original_execution_observed && chosen.project == 2
        && chosen.project_address == 0x19e7c && chosen.stop_before_address == 0x250cc);
    assert(read(memory, 0x19d85, 1) == 2 && read(memory, 0x19dc9, 1) == 2
        && read(memory, 0x19dca, 2) == 0x102 && read(memory, 0x19dc8, 1) == 1);
    for (unsigned i = 0; i < 16; ++i) assert(read(memory, 0x19d86 + i * 2, 2) == 7);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_research_project_select(selection, dispatch, memory).accepted
        && memory.checksum() == after);
}
} // namespace eon::test
