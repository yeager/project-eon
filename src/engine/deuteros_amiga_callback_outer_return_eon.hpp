#pragma once

#include "engine/deuteros_amiga_callback_third_field_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackOuterReturnEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t return_address = 0x4053e, source_address = 0x12fe4, call_target = 0x37180;
    bool eon_returned = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackOuterReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackOuterReturnEonCheckpoint checkpoint;
};

struct DeuterosAmigaCallbackOuterShiftEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source_value = 0, shifted_value = 0;
    std::uint32_t destination = 0x1f42a, stop_before_address = 0x4054c, call_target = 0x37180;
    std::uint16_t destination_word = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackOuterShiftEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackOuterShiftEonCheckpoint checkpoint;
};

// The callback's final RTS consumes the outer indirect call's return frame.
// The next longword is not assumed to be initialized by the title stage.
[[nodiscard]] inline DeuterosAmigaCallbackOuterReturnEonResult
advance_deuteros_amiga_callback_outer_return(
    const DeuterosAmigaCallbackThirdFieldEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackOuterReturnEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_rendered || !previous.generation || previous.return_address != 0x22c5c
        || !matches(0x40536, 8, "c29b9517c03cb3511150d65e7ad3785aae24ec36cacf2e1901aa233c5c9e8de0")
        || !matches(0x22c5c, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(0x20e02, 6, "0d79f433a8d430ac0940fa10ec344b529cb317360144bd458f478a9fedaf3f12")
        || !matches(0x20dfe, 4, "818eac5cc1991303354a5a2afdea3826ffcee7e444cc743950e3f883eee35a87")) {
        result.error = "Deuteros callback outer return lacks its owned call and tail frames";
        return result;
    }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.eon_returned = true;
    result.accepted = true;
    return result;
}

// Execute only the three local instructions following the callback return.
// The next subroutine is a separate boundary and has no inferred result.
[[nodiscard]] inline DeuterosAmigaCallbackOuterShiftEonResult
advance_deuteros_amiga_callback_outer_shift(
    const DeuterosAmigaCallbackOuterReturnEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackOuterShiftEonResult result;
    const auto code = memory.read_linear_range(0x4053e, 0x0e);
    const auto source = memory.read_linear_range(0x12fe4, 4);
    const auto call = memory.read_linear_range(0x4054c, 6);
    if (!previous.eon_returned || !previous.generation || previous.return_address != 0x4053e
        || previous.source_address != 0x12fe4 || previous.call_target != 0x37180
        || !code || to_hex(sha256(*code)) !=
            "f36e9aa1075648283b8c816f1fc2d95151a5f6086291f7c12dbea6fcad93e243"
        || !call || to_hex(sha256(*call)) !=
            "f141f2171565cf61bc0e1be810056bc14ac1c89107bfc541449205f126f20637"
        || !source) {
        result.error = "Deuteros callback outer shift lacks its owned code or counter cell";
        return result;
    }
    std::uint32_t value = 0;
    for (const auto byte : *source) value = (value << 8U) | byte;
    const auto shifted = value >> 3U;
    const auto word = static_cast<std::uint16_t>(shifted);
    const auto applied = memory.apply({"deuteros-callback-outer-shift-"
        + std::to_string(previous.generation), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f42a},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, word}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.source_value = value;
    result.checkpoint.shifted_value = shifted;
    result.checkpoint.destination_word = word;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
