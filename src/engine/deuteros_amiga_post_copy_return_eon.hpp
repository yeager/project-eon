#pragma once

#include "engine/deuteros_amiga_post_copy_descriptor_eon.hpp"

namespace eon {

struct DeuterosAmigaPostCopyReturnEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t pointer_address = 0x19d1e, pointer_value = 0;
    std::uint32_t return_address = 0x40530, stop_before_address = 0x40530;
    bool eon_returned = false, original_execution_observed = false;
};

struct DeuterosAmigaPostCopyReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostCopyReturnEonCheckpoint checkpoint;
};

// The zero pointer returns from the initializer to its verified caller.
[[nodiscard]] inline DeuterosAmigaPostCopyReturnEonResult
advance_deuteros_amiga_post_copy_return(
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous, const NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostCopyReturnEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_decoded || !previous.generation || previous.stop_before_address != 0x20c80
        || !matches(0x20c80, 8, "457462f38e994a97b0d37b21cbead532d6bfdb685fc3a8c8784cea654422357d")
        || !matches(0x20cb8, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || (invocation == DeuterosAmigaInvocation::initial
            ? !matches(0x4052a, 12, "a0576a478979373bfed3a85a85fd9aef6ff4fe97c28302131dcd4b1cdfb5bb44")
            : !matches(0x20cfe, 6, "55cd6e6c47f0da951f9106ee407f016b66a2960ca6a7c5b32733f366cf25c49c")
                || !matches(0x40536, 8, "c29b9517c03cb3511150d65e7ad3785aae24ec36cacf2e1901aa233c5c9e8de0"))
        || !matches(0x19d1e, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"))
        return reject("Deuteros post-copy return lacks its owned caller or zero pointer");
    result.checkpoint.generation = previous.generation;
    if (invocation == DeuterosAmigaInvocation::nested_initializer) {
        result.checkpoint.return_address = 0x20d04;
        result.checkpoint.stop_before_address = 0x20d04;
    }
    result.checkpoint.eon_returned = true;
    result.accepted = true;
    return result;
}

} // namespace eon
