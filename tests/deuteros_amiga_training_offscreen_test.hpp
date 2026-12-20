#pragma once

#include "engine/deuteros_amiga_training_offscreen_eon.hpp"

#include <cassert>
#include <algorithm>

// Invoke on the actual Training view's owned memory, before the next caller.
inline void test_deuteros_amiga_training_offscreen(
    const eon::DeuterosAmigaTrainingViewEonResult& view,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    const auto before = memory.checksum();
    auto invalid = view;
    invalid.eon_decoded = false;
    auto branch = memory;
    assert(!advance_deuteros_amiga_training_offscreen(invalid, graphics, branch).accepted
        && branch.checksum() == before);
    auto damaged = memory;
    const auto byte = damaged.read_linear_range(0x49162, 1);
    assert(byte);
    assert(damaged.apply({"test-deuteros-training-offscreen-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x49162},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*byte)[0] ^ 1U)}}}).accepted);
    const auto damaged_before = damaged.checksum();
    assert(!advance_deuteros_amiga_training_offscreen(view, graphics, damaged).accepted
        && damaged.checksum() == damaged_before);
    const auto source_before = memory.read_linear_range(0x4915e, 5525);
    const auto neighbor_before = memory.read_linear_range(0x256b8, 8);
    const auto result = advance_deuteros_amiga_training_offscreen(view, graphics, branch);
    if (!result.accepted) throw std::runtime_error("Deuteros Training offscreen: " + result.error);
    assert(result.eon_decoded && !result.original_execution_observed
        && result.generation == view.generation && result.selection_sequence == view.selection_sequence
        && result.source == 0x4915e && result.source_read_end == 0x4a6f3
        && result.source_cursor == 0x4a6f1 && result.destination == 0x256c0
        && result.output_bytes == 6864 && result.stop_before_address == 0x2e526
        && (result.packet_families == std::array<std::uint32_t, 4>{73, 28, 2, 6}));
    std::vector<std::uint8_t> output;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 78; ++row) {
            const auto bytes = branch.read_linear_range(0x256c0U + plane * 0x1a40U + row * 0x38U, 22);
            assert(bytes);
            output.insert(output.end(), bytes->begin(), bytes->end());
        }
    assert(to_hex(sha256(output)) == "aeef15824609e36e62b3f82c7eb7addc1afb43e17a47c18fa835ca78e3ad6c3a");
    assert(branch.read_linear_range(0x4915e, 5525) == source_before
        && branch.read_linear_range(0x256b8, 8) == neighbor_before && memory.checksum() == before);
}

// Replay only the owned source ranges from the live checkpoint. The prior
// view's geometry is restored in this private test memory, never in the host.
inline void test_deuteros_amiga_training_offscreen_replay(
    const eon::DeuterosAmigaTrainingViewEonResult& view,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-offscreen-live-replay", true, {}};
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 9>{{
        {0x24236, 6}, {0x2e51c, 10}, {0x413a4, 14}, {0x41fd6, 4},
        {0x41bb4, 0xbe}, {0x41c72, 0xd2}, {0x41d44, 0xfe},
        {0x4915e, 5525}, {0x1f168, 4}}}) {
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
    seed.effects.push_back({seed.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x410c8}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::big_endian, 0x44});
    seed.effects.push_back({seed.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x410ca}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::big_endian, 0x80a8});
    assert(memory.apply(seed).accepted);
    test_deuteros_amiga_training_offscreen(view, graphics, memory);
}
