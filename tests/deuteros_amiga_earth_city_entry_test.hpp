#pragma once

#include "engine/deuteros_amiga_earth_city_entry_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_selected_hover_text(std::span<const std::uint8_t> stage,
    std::span<const std::uint8_t> selected_copy) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-earth-city-hover-seed", true, {}};
    const auto byte = [&](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto longword = [&](std::uint32_t address, std::uint32_t value) {
        for (std::uint32_t i = 0; i < 4; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> (24U - 8U * i)));
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::size_t>, 6>{{
            {0x2248c, 0x14}, {0x1fb9a, 0x18}, {0x1fa00, 0x40},
            {0x1fbe6, 8}, {0x1fc22, 0xe8}, {0x1f46e, 0x2f8}}}) {
        const auto offset = address - 0x13000U;
        assert(offset <= stage.size() && size <= stage.size() - offset);
        for (std::size_t i = 0; i < size; ++i) byte(address + static_cast<std::uint32_t>(i), stage[offset + i]);
    }
    assert(selected_copy.size() == 0x2880);
    assert(to_hex(sha256(selected_copy)) ==
        "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626");
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 2>{{
            {0x1c48a, 2}, {0x1c7e2, 10}}})
        for (std::uint32_t i = 0; i < size; ++i)
            byte(address + i, selected_copy[address + i - 0x1c482U]);
    constexpr std::uint32_t display = 0x90000, cursor = display + 0xa0;
    longword(0x22292, 4); longword(0x1f97c, 0x1c482);
    longword(0x1f974, cursor); byte(0x1f98e, 0);
    longword(0x1f99c, 0x1f46e); longword(0x1f9a0, 1);
    longword(0x1f96c, 0x1f964); longword(0x1f970, 0x1f8ec);
    longword(0x1f168, display);
    for (std::uint32_t i = 0; i < 8; ++i) {
        byte(0x1f8ec + i, 0); byte(0x1f964 + i, 0xff);
    }
    for (std::uint32_t x = 0; x < 9; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t p = 0; p < 4; ++p)
                byte(cursor + x + y * 0x28U + p * 0x1f40U, 0);
    assert(memory.apply(seed).accepted);
    DeuterosAmigaHoverHighlightEonCheckpoint highlight;
    highlight.generation = 1; highlight.selection_sequence = 2;
    highlight.stream = 0x1c7c3; highlight.cursor = cursor;
    highlight.stop_before_address = 0x2248c; highlight.eon_applied = true;
    DeuterosAmigaTitleHitSelectionOutcome selection;
    selection.sequence = 2; selection.selector_identity = 4;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1; graphics.display_base = display;
    const auto result = advance_deuteros_amiga_hover_text(highlight, selection, graphics, memory);
    if (!result.accepted) {
        using namespace deuteros_action_button_detail;
        std::string details;
        for (const auto& [address, size, hash] : std::array<std::tuple<std::uint32_t, std::size_t, std::string_view>, 7>{{
                {0x2248c, 0x14, "8d502b5f1305218a1c6470f721be3bf1f310a4cbc9ed746de30120fa4878615a"},
                {0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"},
                {0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e"},
                {0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"},
                {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
                {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"},
                {0x1c7e2, 10, "105f770919190e9f86db5ba67fd30d16b50ca172ad0afda77baaa303aa9ba9f1"}}})
            if (!matches(memory, address, size, hash)) details += " hash@" + std::to_string(address);
        for (const auto& [address, size, expected] : std::array<std::tuple<std::uint32_t, unsigned, std::uint32_t>, 8>{{
                {0x22292, 4, 4}, {0x1f97c, 4, 0x1c482}, {0x1f974, 4, cursor},
                {0x1f98e, 1, 0}, {0x1f99c, 4, 0x1f46e}, {0x1f9a0, 4, 1},
                {0x1f96c, 4, 0x1f964}, {0x1f970, 4, 0x1f8ec}}})
            if (read(memory, address, size) != expected) details += " value@" + std::to_string(address);
        throw std::runtime_error("Deuteros selected hover fixture: " + result.error + details);
    }
    assert(result.accepted && result.checkpoint.source_offset == 0x15fe0
        && result.checkpoint.source_size == 9 && result.checkpoint.cursor_after == cursor + 9
        && result.checkpoint.text_key == "deuteros.amiga.title.earth-city"
        && !result.checkpoint.original_execution_observed);
    assert(memory.read_linear_range(0x1c7e2, 10) ==
        std::optional{std::vector<std::uint8_t>(selected_copy.begin() + (0x1c7e2 - 0x1c482),
            selected_copy.begin() + (0x1c7e2 - 0x1c482) + 10)});
}

// Detached fixture for the actual title image and the source-defined hover
// flag. The live host must supply its own input and selection checkpoints.
inline void test_deuteros_amiga_earth_city_entry(std::span<const std::uint8_t> stage,
    std::span<const std::uint8_t> selected_copy,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-earth-city-entry-seed", true, {}};
    const auto byte = [&](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto copy = [&](std::uint32_t address, std::uint32_t size) {
        const auto offset = address - 0x13000U;
        assert(offset <= stage.size() && size <= stage.size() - offset);
        for (std::uint32_t i = 0; i < size; ++i) byte(address + i, stage[offset + i]);
    };
    copy(0x20cfe, 104); copy(0x20e18, 0x52); copy(0x19646, 2);
    copy(0x22354, 60); copy(0x212b0, 64);
    // The selected disk copy owns the hover label, not the pre-copy stage.
    assert(selected_copy.size() == 0x2880);
    assert(to_hex(sha256(selected_copy)) ==
        "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626");
    for (std::uint32_t i = 0; i < 10; ++i)
        byte(0x1c7e2U + i, selected_copy[0x1c7e2U - 0x1c482U + i]);
    byte(0x1ffd4, 0); byte(0x1ffd5, 1); byte(0x1ffd9, 1);
    byte(0x22292, 0); byte(0x22293, 0); byte(0x22294, 0); byte(0x22295, 4);
    byte(0x2229e, 0); byte(0x2229f, 7); byte(0x3f7be, 0); byte(0x3f7bf, 0x0c);
    assert(memory.apply(seed).accepted);

    DeuterosAmigaHoverTextEonCheckpoint hover;
    hover.generation = 1; hover.selection_sequence = 2; hover.source_offset = 0x15fe0;
    hover.source_size = 9; hover.stop_before_address = 0x1fbae;
    hover.text_key = "deuteros.amiga.title.earth-city"; hover.eon_rendered = true;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    button.generation = 1; button.host_event_count = 3; button.stop_before_address = 0x22354;
    button.pointer_x = 200; button.pointer_y = 100; button.input_word = 1; button.eon_applied = true;
    DeuterosAmigaTitleHitSelectionOutcome selection;
    selection.sequence = 2; selection.branch = DeuterosAmigaTitleHitMapBranch::upper;
    selection.mouse_x = 200; selection.mouse_y = 100; selection.map_slot = 6;
    selection.map_slot_valid = true; selection.selector_index = 7; selection.selector_identity = 4;
    selection.dispatch_target = 0x20cfe; selection.stop_before_address = 0x22354;
    selection.selector_entry_address = 0x223f0; selection.caller_indirect_call_address = 0x2238e;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
    dispatch.sequence = 2; dispatch.selector_index = 7; dispatch.selector_identity = 4;
    dispatch.selected_row_address = 0x3f93c; dispatch.mode_word = 4;
    dispatch.flags_before = 4; dispatch.flags_after = 0x0c; dispatch.action_target = 0x20cfe;
    dispatch.stop_before_address = 0x2238e;

    const auto before = memory.checksum();
    auto invalid = hover; invalid.selection_sequence = 1;
    assert(!advance_deuteros_amiga_earth_city_entry(invalid, button, selection, dispatch,
        profile, stage, memory).accepted);
    assert(memory.checksum() == before);
    auto corrupted = memory;
    assert(corrupted.apply({"test-earth-city-corrupt-source", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c7e2},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>(selected_copy[0x1c7e2U - 0x1c482U] ^ 0xffU)}}}).accepted);
    const auto corrupted_before = corrupted.checksum();
    assert(!advance_deuteros_amiga_earth_city_entry(hover, button, selection, dispatch,
        profile, stage, corrupted).accepted);
    assert(corrupted.checksum() == corrupted_before);
    auto prior_action = memory;
    assert(prior_action.apply({"test-earth-city-prior-action-flags", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x0f}}}).accepted);
    auto retained_flags = dispatch;
    retained_flags.flags_before = 0x0f; retained_flags.flags_after = 0x0f;
    assert(advance_deuteros_amiga_earth_city_entry(hover, button, selection, retained_flags,
        profile, stage, prior_action).accepted);
    const auto result = advance_deuteros_amiga_earth_city_entry(
        hover, button, selection, dispatch, profile, stage, memory);
    assert(result.accepted && result.checkpoint.title_action_candidate
        && result.checkpoint.selected_selector_index == 7
        && result.checkpoint.stop_before_address == 0x20e6a
        && !result.checkpoint.title_action_call_executed
        && result.checkpoint.eon_branch_only);
    const auto value = memory.read_linear_range(0x13006, 2);
    assert(value && (*value)[0] == 0 && (*value)[1] == 0);
}
