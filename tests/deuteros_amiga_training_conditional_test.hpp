#pragma once

#include "engine/deuteros_amiga_training_conditional_eon.hpp"

#include <cassert>
#include <algorithm>

// Run at the owned $2e526 boundary, before any later caller executes.
inline void test_deuteros_amiga_training_conditional(
    const eon::DeuterosAmigaTrainingOffscreenEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    const auto result = advance_deuteros_amiga_training_conditional(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Training conditional: " + result.error);
    assert(result.eon_resolved && !result.original_execution_observed
        && result.generation == previous.generation && result.selection_sequence == previous.selection_sequence
        && result.stop_before_address == 0x2e55e && result.tail_target == 0x2d580
        && result.skipped_calls == 3 && (result.conditions == std::array<std::uint16_t, 3>{0, 0, 0})
        && memory.checksum() == checksum);
    auto invalid = previous;
    invalid.eon_decoded = false;
    assert(!advance_deuteros_amiga_training_conditional(invalid, graphics, memory).accepted);
    for (std::uint32_t i = 0; i < 3; ++i) {
        auto damaged = memory;
        const auto applied = damaged.apply({"test-training-condition-" + std::to_string(i), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19d64U + i * 2U},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1}}});
        assert(applied.accepted);
        const auto damaged_checksum = damaged.checksum();
        assert(!advance_deuteros_amiga_training_conditional(previous, graphics, damaged).accepted
            && damaged.checksum() == damaged_checksum);
    }
}

inline void test_deuteros_amiga_training_conditional_replay(
    const eon::DeuterosAmigaTrainingOffscreenEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-conditional-live-replay", true, {}};
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 3>{{
        {0x2e526, 0x3e}, {0x19d64, 6}, {0x410c8, 4}}}) {
        for (std::uint32_t offset = 0; offset < size; ++offset) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address + offset};
            const auto cell = std::lower_bound(checkpoint.initialized_bytes.begin(),
                checkpoint.initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != checkpoint.initialized_bytes.end() && cell->location == location);
            seed.effects.push_back({seed.effects.size() + 1U, location, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, cell->value});
        }
    }
    assert(memory.apply(seed).accepted);
    test_deuteros_amiga_training_conditional(previous, graphics, memory);
}
