#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct DeuterosShuttleDisplayDispatchEon {
    bool accepted = false, changed = false;
    std::uint32_t value = 0, detail = 0, next = 0;
};

// $30274 calls $20aa6 with mode 2 selected by the shuttle panel. Preserve
// the cache and caller values; the drawing service at $20ae2 is separate.
[[nodiscard]] inline DeuterosShuttleDisplayDispatchEon
advance_deuteros_shuttle_display_dispatch_eon(NativeRuntimeMemory& memory,
                                               const std::string& identity) {
    DeuterosShuttleDisplayDispatchEon result;
    const auto matches = [&memory](std::uint32_t at, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(at, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t at, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(at, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (identity.empty() || !matches(0x30274, 6, "c90036995246304f35f298ebf7eca76064ec8fd129dd55ac91ab30680f744e52")
        || !matches(0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(0x20abc, 0x1c, "7538434350608604701449a47250d738c864db770c17ce5fdbf49e3b1b5fc7c0")
        || !matches(0x20b20, 0x1c, "ed9908e32c220dad14925e5ffd9db8d26698dbd8cd741c80abc55b814764e632")
        || !matches(0x20b60, 0x10, "c021e72f17a634da0a19e07aa95990b3baae22dbe5155ab2a32fcc6359651dd0")
        || !matches(0x20ad2, 0x1a, "ce2e4a7ffe4e7f110b00155866713d8ce57495cc15d27e2c0a1258131ffceb9d")
        || read(0x1be86, 1) != 2) return result;
    const auto source = read(0x19d48, 1), cached = read(0x1be88, 4), detail = read(0x1be8c, 4);
    if (!source || !cached || !detail) return result;
    result.value = 0x80000000U | *source;
    result.detail = 0x13;
    result.changed = *cached != result.value || *detail != result.detail;
    result.next = result.changed ? 0x20ae2U : 0x3027aU;
    if (result.changed) {
        const auto applied = memory.apply({identity, true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.detail}}});
        if (!applied.accepted) return {};
    }
    result.accepted = true;
    return result;
}

} // namespace eon
