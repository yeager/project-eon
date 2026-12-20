#pragma once

#include "engine/deuteros_amiga_callback_guard_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackGuardValueEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t table_address = 0, counter_value = 0, result_d0 = 0;
    std::uint32_t stop_before_address = 0x371a4;
    std::uint16_t seed_after = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackGuardValueEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackGuardValueEonCheckpoint checkpoint;
};

// The zero-guard path calls the local word-table helper. Its counter is
// read from owned memory; no host clock or random generator is used.
[[nodiscard]] inline DeuterosAmigaCallbackGuardValueEonResult
advance_deuteros_amiga_callback_guard_value(
    const DeuterosAmigaCallbackGuardEonCheckpoint& guard,
    const DeuterosAmigaCallbackOuterShiftEonCheckpoint& shift, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackGuardValueEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!guard.eon_applied || guard.returned || guard.initial_guard != 0
        || guard.stop_before_address != 0x37192 || !shift.eon_applied
        || !guard.generation || guard.generation != shift.generation
        || !matches(0x37192, 0x12, "d786b4fd5e279eaeae505db3b2fce6b1ab3014fa8b210a530aa2f2ef294a3adb")
        || !matches(0x1f42c, 0x26, "0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050")
        || read(0x3717e, 1) != std::optional<std::uint32_t>{1}) {
        result.error = "Deuteros callback guard value lacks its owned call and helper";
        return result;
    }
    const auto seed = read(0x1f42a, 2), counter = read(0x20284, 4);
    if (!seed || !counter || *seed != shift.destination_word) {
        result.error = "Deuteros callback guard value lacks its owned seed or counter";
        return result;
    }
    const auto table_address = 0x20aa6U + (*seed & 0x3ffeU);
    const auto table_word = read(table_address, 2);
    if (!table_word) {
        result.error = "Deuteros callback guard table word is unowned";
        return result;
    }
    const auto d0 = ((shift.shifted_value & 0xffff0000U) | *table_word) + *counter;
    const auto seed_after = static_cast<std::uint16_t>(*seed + d0);
    const auto result_d0 = (d0 & 0xffff0000U) | ((d0 & 0x7fU) + 1U);
    const auto applied = memory.apply({"deuteros-callback-guard-value-"
        + std::to_string(guard.generation), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f42a},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, seed_after},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1380e},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, result_d0 & 0xffffU},
        }});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = guard.generation;
    result.checkpoint.table_address = table_address;
    result.checkpoint.counter_value = *counter;
    result.checkpoint.result_d0 = result_d0;
    result.checkpoint.seed_after = seed_after;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
