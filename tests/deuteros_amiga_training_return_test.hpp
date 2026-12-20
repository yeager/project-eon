#pragma once

#include "engine/deuteros_amiga_training_return_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_return(
    const eon::DeuterosAmigaTrainingBlitEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto checksum = memory.checksum();
    auto branch = memory;
    const auto result = advance_deuteros_amiga_training_return(previous, graphics, branch);
    if (!result.accepted) throw std::runtime_error("Deuteros Training return: " + result.error);
    assert(result.eon_applied && !result.original_execution_observed
        && result.generation == previous.generation && result.selection_sequence == previous.selection_sequence
        && result.cursor == 0x241cc && result.glyph_index == 0x22 && result.stop_before_address == 0x24292
        && (result.cursor_words == std::array<std::uint16_t, 3>{0xfb, 0xc9, 0x29}));
    assert(deuteros_action_button_detail::read(branch, 0x241ce, 2) == 0xfb
        && deuteros_action_button_detail::read(branch, 0x241d0, 2) == 0xc9
        && deuteros_action_button_detail::read(branch, 0x241d2, 2) == 0x29
        && memory.checksum() == checksum);
    for (const auto address : {0x2e432U, 0x19dfcU, 0x19dc6U}) {
        auto damaged = memory;
        const auto value = damaged.read_linear_range(address, 1);
        assert(value);
        assert(damaged.apply({"test-training-return-guard-" + std::to_string(address), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*value)[0] | 1U)}}}).accepted);
        const auto damaged_checksum = damaged.checksum();
        assert(!advance_deuteros_amiga_training_return(previous, graphics, damaged).accepted
            && damaged.checksum() == damaged_checksum);
    }
}

inline void test_deuteros_amiga_training_return_replay(
    const eon::DeuterosAmigaTrainingBlitEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-return-live-replay", true, {}};
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 6>{{
        {0x2423c, 0x5c}, {0x2e438, 0x26}, {0x2d580, 0x42}, {0x2e432, 3}, {0x19dfc, 2}, {0x19dc6, 2}}}) {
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
    test_deuteros_amiga_training_return(previous, graphics, memory);
}
