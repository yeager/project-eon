#pragma once

#include "engine/deuteros_amiga_callback_outer_return_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackGuardEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint8_t initial_guard = 0;
    std::uint32_t stop_before_address = 0, return_address = 0x40552;
    bool eon_applied = false, returned = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackGuardEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackGuardEonCheckpoint checkpoint;
};

// The caller enters $37180 at $4054c. A nonzero guard returns immediately;
// the zero path sets the guard and stops before the separate $1f42c call.
[[nodiscard]] inline DeuterosAmigaCallbackGuardEonResult
advance_deuteros_amiga_callback_guard(
    const DeuterosAmigaCallbackOuterShiftEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackGuardEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto guard = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x3717e});
    if (!previous.eon_applied || !previous.generation || previous.stop_before_address != 0x4054c
        || previous.call_target != 0x37180 || !guard
        || !matches(0x4054c, 6, "f141f2171565cf61bc0e1be810056bc14ac1c89107bfc541449205f126f20637")
        || !matches(0x37180, 0x12, "5585d0b5a7b2441cde60db80c4a57a52b493f28c108df35ceec245d65a393270")
        || !matches(0x37192, 6, "a7e5b6954e04e41953addf6d72a49da53f4b75e15a574be439f14eda04411b6c")) {
        result.error = "Deuteros callback guard lacks its owned call, code or state";
        return result;
    }
    if (*guard == 0) {
        const auto applied = memory.apply({"deuteros-callback-guard-"
            + std::to_string(previous.generation), true, {{1,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3717e},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.initial_guard = *guard;
    result.checkpoint.returned = *guard != 0;
    result.checkpoint.stop_before_address = *guard != 0 ? 0x40552 : 0x37192;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
