#pragma once

#include "engine/deuteros_amiga_callback_cursor_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackNumericEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t value = 0, first_saved_long = 0, second_saved_long = 0;
    std::uint32_t d0 = 0, d1 = 0, stop_before_address = 0x22c24, call_target = 0x1fe7a;
    bool eon_prepared = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackNumericEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackNumericEonCheckpoint checkpoint;
};

// Model the unsigned 68000 division prefix and retain the two stack values
// in the checkpoint. The formatting service remains a separate boundary.
[[nodiscard]] inline DeuterosAmigaCallbackNumericEonResult
advance_deuteros_amiga_callback_numeric(
    const DeuterosAmigaCallbackCursorEonCheckpoint& previous, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaCallbackNumericEonResult result;
    const auto code = memory.read_linear_range(0x22bf2, 0x32);
    const auto bytes = memory.read_linear_range(0x1378e, 4);
    if (!previous.eon_positioned || !previous.generation || previous.stop_before_address != 0x22bf2
        || !code || to_hex(sha256(*code)) !=
            "66d450ff1e2bb0b34e5135627a5ccb9d2361dc08d821bc34e830f0b835bd9803"
        || !bytes || !memory.read_linear_range(0x1fe54, 1)) {
        result.error = "Deuteros callback numeric prefix lacks its owned code or value";
        return result;
    }
    std::uint32_t value = 0;
    for (const auto byte : *bytes) value = (value << 8U) | byte;
    const auto quotient = value / 10000U, remainder = value % 10000U;
    if (quotient > 0xffffU) {
        result.error = "Deuteros callback division would overflow the word quotient";
        return result;
    }
    const auto tens = quotient / 10U, digit = quotient % 10U;
    const auto hundreds = remainder / 100U, tail = remainder % 100U;
    const auto first_saved = (digit << 16U) | tens;
    const auto second_saved = (tail << 16U) | hundreds;
    const auto d0 = digit * 100U + hundreds;
    NativeRuntimeEffectBatch effects{"deuteros-callback-numeric-" + std::to_string(previous.generation) + std::string(scope),
        true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1fe54},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.value = value;
    result.checkpoint.first_saved_long = first_saved;
    result.checkpoint.second_saved_long = second_saved;
    result.checkpoint.d0 = d0;
    result.checkpoint.d1 = second_saved;
    result.checkpoint.eon_prepared = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
