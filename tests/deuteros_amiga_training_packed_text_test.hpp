#pragma once

#include "engine/deuteros_amiga_training_packed_text_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_packed_text_replay(
    const eon::DeuterosAmigaChangedModeStreamEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-packed-seed", true, {}};
    const auto copy = [&checkpoint, &seed](std::uint32_t address, std::uint32_t size) {
        for (std::uint32_t offset = 0; offset < size; ++offset) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address + offset};
            const auto cell = std::lower_bound(checkpoint.initialized_bytes.begin(),
                checkpoint.initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != checkpoint.initialized_bytes.end() && cell->location == location);
            seed.effects.push_back({seed.effects.size() + 1U, location, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, cell->value});
        }
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 20>{{
        {0x1ff08, 0xc0}, {0x20b18, 8}, {0x1e882, 2}, {0x1e9da, 4}, {0x2ba98, 4},
        {0x1fede, 16}, {0x1feee, 16}, {0x1fc22, 0xe8}, {0x1f46e, 0x2f8},
        {0x1c486, 2}, {0x1c7d1, 2}, {0x1be88, 8}, {0x1be86, 1}, {0x1f974, 4},
        {0x1f98c, 1}, {0x1f98e, 1}, {0x1f99c, 8}, {0x1f96c, 8}, {0x1f168, 4}, {0x1f8ec, 8}}})
        copy(address, size);
    copy(0x1f964, 8);
    copy(0x1e884, 2);
    copy(0x1e9de, 3);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 8; ++row)
            copy(previous.cursor + plane * 0x1f40U + row * 0x28U, 5);
    assert(memory.apply(seed).accepted);
    {
        auto moon = memory;
        assert(moon.apply({"test-deuteros-training-packed-moon", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x80000001U}}}).accepted);
        const auto rendered = advance_deuteros_amiga_training_packed_text(previous, graphics, moon);
        if (!rendered.accepted) throw std::runtime_error("Deuteros Training packed Moon: " + rendered.error);
        assert(rendered.text_key == "deuteros.amiga.title.moon" && rendered.source_offset == 98780
            && rendered.source_size == 3 && rendered.cursor_after == previous.cursor + 4U
            && rendered.continuation_cursor == previous.cursor + 5U);
        constexpr std::array<std::uint8_t, 4> glyphs{'M', 'o', 'n', 'd'};
        const auto font = *moon.read_linear_range(0x1f46e, 0x2f8);
        const auto bg = *moon.read_linear_range(0x1f8ec, 8), fg = *moon.read_linear_range(0x1f964, 8);
        for (std::uint32_t x = 0; x < 4; ++x)
            for (std::uint32_t row = 0; row < 8; ++row)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto bits = font[(glyphs[x] - 0x20U) * 8U + row];
                    const auto expected = static_cast<std::uint8_t>((bg[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                        | (fg[plane * 2U + 1U] & bits));
                    assert(deuteros_action_button_detail::read(moon,
                        previous.cursor + x + row * 0x28U + plane * 0x1f40U, 1) == expected);
                }
    }
    auto damaged = memory;
    const auto byte = *deuteros_action_button_detail::read(damaged, 0x1e9da, 1);
    assert(damaged.apply({"test-deuteros-training-packed-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1e9da}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, byte ^ 1U}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_training_packed_text(previous, graphics, damaged).accepted
        && damaged.checksum() == checksum);
    const auto result = advance_deuteros_amiga_training_packed_text(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Training packed text: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed
        && result.position == previous.cursor && result.cursor_after == previous.cursor + 4U
        && result.continuation_cursor == previous.cursor + 5U && result.source_offset == 98776
        && result.source_size == 4 && result.text_key == "deuteros.amiga.title.earth"
        && result.stop_before_address == 0x1fb9a
        && deuteros_action_button_detail::read(memory, 0x1f974, 4) == result.continuation_cursor);
    constexpr std::array<std::uint8_t, 5> glyphs{'E', 'r', 'd', 'e', ' '};
    const auto font = *memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = *memory.read_linear_range(0x1f8ec, 8), fg = *memory.read_linear_range(0x1f964, 8);
    for (std::uint32_t x = 0; x < 5; ++x)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = font[(glyphs[x] - 0x20U) * 8U + row];
                const auto expected = static_cast<std::uint8_t>((bg[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | (fg[plane * 2U + 1U] & bits));
                assert(deuteros_action_button_detail::read(memory,
                    previous.cursor + x + row * 0x28U + plane * 0x1f40U, 1) == expected);
            }
}
