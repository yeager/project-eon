#pragma once

#include "engine/deuteros_amiga_training_mode_return_eon.hpp"

#include <algorithm>
#include <cassert>

inline void test_deuteros_amiga_training_mode_return_replay(
    const eon::DeuterosAmigaTrainingCompleteEonResult& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-mode-return-seed", true, {}};
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 9>{{
        {0x22390, 0x20}, {0x20aa6, 0x16}, {0x20abc, 0x64}, {0x20b20, 0x40},
        {0x222b2, 4}, {0x1be86, 1}, {0x222be, 1}, {0x22d34, 2}, {0x19d1a, 1}}}) {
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
    copy(0x19d48, 1);
    copy(0x1be88, 8);
    assert(memory.apply(seed).accepted);
    auto unchanged = memory;
    const auto value = 0x80000000U | *deuteros_action_button_detail::read(memory, 0x19d48, 1);
    const auto detail_byte = *deuteros_action_button_detail::read(memory, 0x19d1a, 1);
    const auto detail = 0xf0U + (detail_byte == 0 ? 1U + ((value & 0xffU) != 0 ? 1U : 0U) : 0U);
    assert(unchanged.apply({"test-deuteros-training-mode-return-equal", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, value},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, detail}}}).accepted);
    auto changed = unchanged;
    assert(changed.apply({"test-deuteros-training-mode-return-different", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, value ^ 1U}}}).accepted);
    const auto equal_result = advance_deuteros_amiga_training_mode_return(previous, graphics, unchanged);
    assert(equal_result.accepted && !equal_result.cache_updated && equal_result.stop_before_address == 0x2239e);
    const auto changed_result = advance_deuteros_amiga_training_mode_return(previous, graphics, changed);
    assert(changed_result.accepted && changed_result.cache_updated && changed_result.stop_before_address == 0x20ae2
        && changed_result.value == value && changed_result.detail == detail
        && deuteros_action_button_detail::read(changed, 0x1be88, 4) == value
        && deuteros_action_button_detail::read(changed, 0x1be8c, 4) == detail);
    auto damaged = memory;
    const auto opcode = *deuteros_action_button_detail::read(damaged, 0x20abc, 1);
    assert(damaged.apply({"test-deuteros-training-mode-return-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20abc}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, opcode ^ 1U}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_training_mode_return(previous, graphics, damaged).accepted
        && damaged.checksum() == checksum);
}
