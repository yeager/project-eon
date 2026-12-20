#pragma once

#include "engine/deuteros_amiga_training_control_text_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_control_text_replay(
    const eon::DeuterosAmigaTrainingReturnEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-control-live-replay", true, {}};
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
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 9>{{
        {0x1f97c, 4}, {0x1f98e, 1}, {0x1f168, 4}, {0x1fb9a, 24}, {0x1fa00, 0x40},
        {0x1fb00, 0x3a}, {0x1f9b8, 0x1a}, {0x1f9d2, 0x1a}, {0x1c4c6, 2}}}) {
        // The selected copy determines the source address.
        copy(address, size);
    }
    const auto table = std::find_if(seed.effects.begin(), seed.effects.end(), [](const auto& effect) {
        return effect.location.offset == 0x1c4c6;
    });
    assert(table != seed.effects.end() && table->value <= 0xff);
    const auto low = (table + 1)->value;
    const auto offset = (table->value << 8U) | low;
    assert(offset == 0x491 || offset == 0x4ce || offset == 0x4ca);
    copy(0x1c482U + offset, 8);
    assert(memory.apply(seed).accepted);
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(0x1c482U + offset, 1);
    assert(byte && damaged.apply({"test-deuteros-training-control-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c482U + offset},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*byte)[0] ^ 1U)}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_training_control_text(previous, graphics, damaged).accepted
        && damaged.checksum() == checksum);
    const auto result = advance_deuteros_amiga_training_control_text(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Training control: " + result.error);
    assert(result.eon_applied && !result.original_execution_observed
        && result.source == 0x1c482U + offset && result.cursor == graphics.display_base + 0x1047U
        && result.stop_before_address == 0x24298 && result.selection_sequence == previous.selection_sequence
        && deuteros_action_button_detail::read(memory, 0x1f96c, 4) == 0x1f964
        && deuteros_action_button_detail::read(memory, 0x1f970, 4) == 0x1f8ec
        && deuteros_action_button_detail::read(memory, 0x1f974, 4) == result.cursor);
}
