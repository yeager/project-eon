#pragma once

#include "engine/deuteros_amiga_training_complete_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_complete_replay(
    const eon::DeuterosAmigaTrainingNumbersEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-complete-seed", true, {}};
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
    copy(0x242ca, 0x30);
    copy(0x2238e, 2);
    copy(0x1f974, 4);
    assert(memory.apply(seed).accepted);
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(0x242de, 1);
    assert(byte && damaged.apply({"test-deuteros-training-complete-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x242de}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*byte)[0] ^ 1U)}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_training_complete(previous, graphics, damaged).accepted
        && damaged.checksum() == checksum);
    const auto result = advance_deuteros_amiga_training_complete(previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Training completion: " + result.error);
    assert(result.eon_applied && !result.original_execution_observed
        && result.generation == previous.generation && result.selection_sequence == previous.selection_sequence
        && result.callback_pointer == 0x215b6 && result.stop_before_address == 0x22390
        && deuteros_action_button_detail::read(memory, 0x1be86, 1) == 1
        && deuteros_action_button_detail::read(memory, 0x22d34, 2) == 1
        && deuteros_action_button_detail::read(memory, 0x222b2, 4) == 0x215b6);
    auto invalid = previous;
    invalid.values[0] = 0;
    const auto completed_checksum = memory.checksum();
    assert(!advance_deuteros_amiga_training_complete(invalid, graphics, memory).accepted
        && memory.checksum() == completed_checksum);
}
