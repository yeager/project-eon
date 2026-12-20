#pragma once

#include "engine/deuteros_amiga_changed_mode_stream_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_changed_mode_stream_replay(
    const eon::DeuterosAmigaTrainingModeReturnEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    assert(previous.accepted && previous.cache_updated);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-changed-mode-stream-seed", true, {}};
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
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 18>{{
        {0x20ad2, 0x1a}, {0x1fb9a, 0x18}, {0x1fa00, 0x40}, {0x1fb00, 0x3a},
        {0x1f9b8, 0x1a}, {0x1f9d2, 0x1a}, {0x1fe3c, 0x18}, {0x1fbe6, 8},
        {0x1fc22, 0xe8}, {0x1f46e, 8}, {0x1c5da, 2}, {0x1be88, 8},
        {0x222be, 1}, {0x1f97c, 4}, {0x1f98e, 1}, {0x1f99c, 4}, {0x1f9a0, 4},
        {0x1f168, 4}}}) copy(address, size);
    copy(0x1f8ec, 8);
    copy(0x1be86, 1);
    assert(memory.apply(seed).accepted);
    const auto offset = deuteros_action_button_detail::read(memory, 0x1c5da, 2);
    assert(offset == 0x0c33 || offset == 0x0d22);
    const auto stream = offset == 0x0c33 ? 0x1d0b5U : 0x1d1a4U;
    copy(stream, 14);
    const auto row = std::find_if(seed.effects.begin(), seed.effects.end(), [stream](const auto& effect) {
        return effect.location.offset == stream + 2U;
    });
    assert(row != seed.effects.end());
    const auto row_value = row->value, column = (row - 1)->value;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + row_value * 0xa0U + column) & 0xffffU);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t y = 0; y < 8; ++y) copy(cursor + plane * 0x1f40U + y * 0x28U, 18);
    // Replace the initial seed with the complete private replay image.
    NativeRuntimeMemory replay;
    assert(replay.apply(seed).accepted);
    auto damaged = replay;
    const auto byte = *deuteros_action_button_detail::read(damaged, stream, 1);
    assert(damaged.apply({"test-deuteros-changed-mode-stream-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, stream}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, byte ^ 1U}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_training_changed_mode_stream(previous, graphics, damaged).accepted
        && damaged.checksum() == checksum);
    const auto result = advance_deuteros_amiga_training_changed_mode_stream(previous, graphics, replay);
    if (!result.accepted) throw std::runtime_error("Deuteros Training changed mode stream: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed && result.stream_address == stream
        && result.cursor == cursor && result.blank_count == 18 && result.stop_before_address == 0x1ff08
        && deuteros_action_button_detail::read(replay, 0x1f974, 4) == cursor
        && deuteros_action_button_detail::read(replay, 0x1f96c, 4) == 0x1f964);
}
