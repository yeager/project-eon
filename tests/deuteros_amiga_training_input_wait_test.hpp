#pragma once

#include "engine/deuteros_amiga_training_input_wait_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_input_wait_replay(const eon::DeuterosAmigaPackedLabelEonResult& label,
    const eon::DeuterosAmigaTrainingEntryEonResult& entry, const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-input-seed", true, {}};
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
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 10>{{
        {0x1f3e0, 0x18}, {0x22390, 0x1a}, {0x223aa, 0x10}, {0x2022a, 0xe}, {0x20238, 0xe},
        {0x1be86, 1}, {0x1f974, 4}, {0x1ee16, 1}, {0x1ffd8, 2}, {0x1ffd4, 2}}}) copy(address, size);
    copy(0x222be, 1);
    NativeRuntimeMemory memory;
    assert(memory.apply(seed).accepted);
    const auto waiting = advance_deuteros_amiga_training_input_wait(label, entry, std::nullopt,
        entry.host_event_count, memory);
    if (!waiting.accepted) throw std::runtime_error("Deuteros Training input wait: " + waiting.error);
    assert(waiting.checkpoint.waiting_for_release && waiting.checkpoint.stop_before_address == 0x1f3ea);
    assert(!advance_deuteros_amiga_training_input_wait(label, entry, waiting.checkpoint,
        entry.host_event_count, memory).accepted);
    // Model a separate host release in this private replay only.
    assert(memory.apply({"test-deuteros-training-input-release", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto released = advance_deuteros_amiga_training_input_wait(label, entry, waiting.checkpoint,
        entry.host_event_count + 1U, memory);
    const auto sprite = deuteros_action_button_detail::read(memory, 0x1ffd8, 1);
    assert(released.accepted && !released.checkpoint.waiting_for_release && sprite);
    if (*sprite) {
        assert(released.checkpoint.selector_resumed && released.checkpoint.stop_before_address == 0x223f0
            && deuteros_action_button_detail::read(memory, 0x1ffd9, 1) == 0
            && deuteros_action_button_detail::read(memory, 0x222be, 1) == 0);
    } else assert(!released.checkpoint.selector_resumed && released.checkpoint.stop_before_address == 0x20238);
}
