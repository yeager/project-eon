#pragma once

#include "engine/deuteros_amiga_training_packed_label_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_packed_label_replay(
    const eon::DeuterosAmigaTrainingPackedTextEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    assert(previous.accepted && previous.next_index >= 0xf0 && previous.next_index <= 0xf2);
    NativeRuntimeEffectBatch seed{"test-deuteros-training-label-seed", true, {}};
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
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 13>{{
        {0x1fb9a, 0x18}, {0x1fa00, 0x40}, {0x1fabc, 0x10}, {0x1fc22, 0xe8},
        {0x1f46e, 0x2f8}, {0x20af4, 0x2c}, {0x1be88, 8}, {0x1c5da, 2}, {0x1be86, 1},
        {0x1f974, 4}, {0x1f98c, 3}, {0x1f99c, 8}, {0x1f96c, 8}}}) copy(address, size);
    copy(0x1f168, 4);
    copy(0x1f8ec, 8);
    copy(0x1f964, 8);
    const auto table = 0x1c482U + previous.next_index * 2U;
    copy(table, 2);
    const auto table_end = seed.effects.size();
    const auto word = (seed.effects[table_end - 2].value << 8U) | seed.effects[table_end - 1].value;
    const auto stream = static_cast<std::uint32_t>(static_cast<std::int64_t>(0x1c482)
        + static_cast<std::int16_t>(word));
    const std::array<std::uint32_t, 3> sizes{8, 4, 7};
    const std::array<std::uint32_t, 3> english_sizes{7, 4, 6};
    const std::array<std::uint32_t, 3> selected_streams{0x1d796, 0x1d79f, 0x1d7a4};
    const std::array<std::uint32_t, 3> buffers{0x2a854, 0x2a85d, 0x2a862};
    const auto index = previous.next_index - 0xf0U;
    const bool selected_copy = stream == selected_streams[index];
    constexpr std::array<std::uint32_t, 3> english_streams{0x1d652, 0x1d65a, 0x1d65f};
    assert(selected_copy || stream == english_streams[index]);
    const auto size = selected_copy ? sizes[index] : english_sizes[index];
    copy(stream, size + 1U);
    if (selected_copy) copy(buffers[index], size + 1U);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 8; ++row)
            copy(previous.continuation_cursor + plane * 0x1f40U + row * 0x28U, size);
    NativeRuntimeMemory memory;
    assert(memory.apply(seed).accepted);
    auto damaged = memory;
    const auto byte = *deuteros_action_button_detail::read(damaged, stream, 1);
    assert(damaged.apply({"test-deuteros-training-label-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, stream}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, byte ^ 1U}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_training_packed_label(previous, graphics, damaged).accepted
        && damaged.checksum() == checksum);
    const auto result = advance_deuteros_amiga_training_packed_label(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Training packed label: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed && result.stream_address == stream
        && result.position == previous.continuation_cursor && result.glyph_count == size
        && result.cursor_after == result.position + size && result.stop_before_address == 0x1f3e0
        && deuteros_action_button_detail::read(memory, 0x1f974, 4) == result.cursor_after);
    const auto text = *memory.read_linear_range(stream, size);
    const auto font = *memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = *memory.read_linear_range(0x1f8ec, 8), fg = *memory.read_linear_range(0x1f964, 8);
    for (std::uint32_t x = 0; x < size; ++x)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = font[(text[x] - 0x20U) * 8U + row];
                const auto expected = static_cast<std::uint8_t>((bg[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | (fg[plane * 2U + 1U] & bits));
                assert(deuteros_action_button_detail::read(memory,
                    result.position + x + row * 0x28U + plane * 0x1f40U, 1) == expected);
            }
}
