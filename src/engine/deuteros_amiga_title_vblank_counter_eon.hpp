#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct DeuterosAmigaTitleVblankCounterEonResult {
    bool accepted = false;
    std::uint32_t before = 0, after = 0;
    std::string error;
};

// Project the counter increment from the registered title VBL server.
// The remainder of the server is outside this counter-only boundary.
[[nodiscard]] inline DeuterosAmigaTitleVblankCounterEonResult
advance_deuteros_amiga_title_vblank_counter(
    const std::uint64_t generation, const std::uint64_t pulse, NativeRuntimeMemory& memory) {
    DeuterosAmigaTitleVblankCounterEonResult result;
    const auto wrapper = memory.read_linear_range(0x202ca, 0x12);
    const auto increment = memory.read_linear_range(0x202dc, 6);
    const auto counter = memory.read_linear_range(0x20284, 4);
    if (!generation || !pulse || !wrapper || !increment || !counter
        || to_hex(sha256(*wrapper)) !=
            "924393348337ef05a54474d5756a8dc41b5693995886447d3853f2a80207c9fe"
        || to_hex(sha256(*increment)) !=
            "0e685145d296b2cce951a72f22cea65f37c290922b26d1670317aad3bad5a0ee") {
        result.error = "Deuteros title VBL counter lacks its owned server or state";
        return result;
    }
    for (const auto byte : *counter) result.before = (result.before << 8U) | byte;
    result.after = result.before + 4U;
    const auto applied = memory.apply({"deuteros-title-vblank-counter-"
        + std::to_string(generation) + "-" + std::to_string(pulse), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20284},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.after}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.accepted = true;
    return result;
}

} // namespace eon
