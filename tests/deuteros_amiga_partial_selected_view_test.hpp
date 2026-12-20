#pragma once

#include "data/amiga_adf.hpp"
#include "engine/deuteros_amiga_partial_selected_view_eon.hpp"

#include <algorithm>
#include <stdexcept>

// Only the hash-locked caller code is from media. All graph, receipt, palette
// and pixel state below is synthetic, including the deliberately missing bytes.
inline void test_deuteros_amiga_partial_selected_view(const eon::AmigaAdf& disk) {
    using namespace eon;
    const auto require = [](bool condition) {
        if (!condition) throw std::runtime_error("Deuteros partial selected View fixture failed");
    };
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-deuteros-partial-view", true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&setup](std::uint32_t address, W width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& range : {std::pair{0x21300U, 0x34U}, std::pair{0x21380U, 18U},
                              std::pair{0x21430U, 122U}, std::pair{0x216d0U, 46U}}) {
        const auto bytes = disk.bytes(range.first - 0x1a800U, range.second);
        for (std::size_t i = 0; i < bytes.size(); ++i)
            add(range.first + static_cast<std::uint32_t>(i), W::byte, bytes[i]);
    }
    constexpr std::uint32_t view = 0x12f00, base = 0x14000, library = 0xff0000;
    add(0x12fec, W::longword, library);
    add(0x21266, W::longword, 0x80000);
    add(0x21696, W::word, 3);
    add(view, W::longword, view + 0x12);
    add(view + 0x2a, W::word, 320);
    add(view + 0x2c, W::word, 200);
    add(view + 0x36, W::longword, view + 0x62);
    add(view + 0x66, W::longword, view + 0x3a);
    add(view + 0x3a, W::word, 40);
    add(view + 0x3c, W::word, 200);
    add(view + 0x3f, W::byte, 4);
    for (std::uint32_t p = 0; p < 4; ++p) {
        add(view + 0x42 + p * 4U, W::longword, base + p * 8000U);
        add(base + p * 8000U, W::byte, p == 0 ? 0x80 : 0);
    }
    // One byte in the next group is missing, so its eight pixels stay unknown.
    for (std::uint32_t p = 0; p < 3; ++p) add(base + p * 8000U + 1, W::byte, 0xff);
    add(0x12ff0, W::longword, 0x90000);
    require(memory.apply(setup).accepted);
    struct Plan {
        std::uint32_t pending_read_instruction = 0x216d0, pending_read_address = 0x21696;
        std::uint32_t next_call_address = 0x216ee, next_return_address = 0x216f2;
        std::uint32_t local_call_target = 0;
        std::int16_t next_vector = -0xde;
    } plan;
    const auto prefix = validate_deuteros_amiga_scheduler_view_prefix_eon(plan, 1, memory);
    auto palette = capture_deuteros_amiga_viewport_palette_eon(
        {1, 5, 0x2132a, view + 0x12, 0x80000, library, 16, -0xc0}, memory);
    // Palette source is separately owned for the capture.
    require(prefix.accepted);
    NativeRuntimeEffectBatch colors{"test-deuteros-partial-palette", true, {}};
    for (std::uint32_t i = 0; i < 16; ++i)
        colors.effects.push_back({colors.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x80000 + i * 2U},
            W::word, NativeRuntimeByteOrder::big_endian, i});
    require(memory.apply(colors).accepted);
    palette = capture_deuteros_amiga_viewport_palette_eon(
        {1, 5, 0x2132a, view + 0x12, 0x80000, library, 16, -0xc0}, memory);
    require(palette.accepted);
    DeuterosAmigaLoadViewReceipt receipt{1, 10, 11, 0x216ee, 0x216f2, view,
        library, -0xde, 0x216f2, 0xdff01f, 0x20};
    const auto revision = memory.revision();
    const auto frame = prepare_deuteros_amiga_partial_selected_view_eon(prefix, receipt, palette, 1, memory);
    require(frame.accepted && frame.links.bitmap == view + 0x3a && frame.known_pixels == 8
        && frame.color_indices[0] == 1 && frame.color_indices[1] == 0
        && frame.rgba[2] == 17 && frame.rgba[3] == 255
        && frame.color_indices[8] == 0xff && frame.rgba[8 * 4 + 3] == 0
        && !frame.original_execution_observed && memory.revision() == revision);
    const auto snapshot = make_deuteros_amiga_partial_view_snapshot_eon(frame, 2);
    require(snapshot && snapshot->frame_counter == 3 && snapshot->runtime_memory_revision == revision
        && snapshot->color_indices[8] == 0xff && snapshot->rgba[8 * 4 + 3] == 0);
    auto unknown = frame;
    std::ranges::fill(unknown.color_indices, 0xff);
    std::ranges::fill(unknown.rgba, 0);
    unknown.known_pixels = 0;
    const auto empty_view = make_deuteros_amiga_partial_view_snapshot_eon(unknown, 3);
    require(empty_view && empty_view->selected_view == view && empty_view->rgba[3] == 0);
    auto new_palette = palette.colors;
    new_palette[1] = 0xf00;
    const auto recolored = recolor_deuteros_amiga_partial_view_snapshot_eon(*snapshot, new_palette, 3);
    require(recolored && recolored->rgba[0] == 255 && recolored->rgba[1] == 0
        && recolored->rgba[2] == 0 && recolored->rgba[3] == 255
        && recolored->rgba[8 * 4 + 3] == 0 && recolored->color_indices[8] == 0xff);
    auto damaged = *snapshot;
    damaged.rgba[8 * 4 + 3] = 255;
    require(!recolor_deuteros_amiga_partial_view_snapshot_eon(damaged, new_palette, 3));
    new_palette[1] = 0x1000;
    require(!recolor_deuteros_amiga_partial_view_snapshot_eon(*snapshot, new_palette, 3));
    auto wrong = palette;
    wrong.viewport = 0x12e12;
    require(!prepare_deuteros_amiga_partial_selected_view_eon(prefix, receipt, wrong, 1, memory).accepted);
    wrong = palette; wrong.sequence = receipt.call_sequence;
    require(!prepare_deuteros_amiga_partial_selected_view_eon(prefix, receipt, wrong, 1, memory).accepted);
    wrong = palette; wrong.colors[0] = 0x1000;
    require(!prepare_deuteros_amiga_partial_selected_view_eon(prefix, receipt, wrong, 1, memory).accepted);
    receipt.wait_value = 0;
    require(!prepare_deuteros_amiga_partial_selected_view_eon(prefix, receipt, palette, 1, memory).accepted);
}
