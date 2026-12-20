#pragma once

#include "engine/deuteros_amiga_clock_code_verification_cache_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_clock_code_verification_cache(const NativeRuntimeMemory& original) {
    constexpr std::string_view hash = "924393348337ef05a54474d5756a8dc41b5693995886447d3853f2a80207c9fe";
    DeuterosClockCodeVerificationCacheEon cache;
    assert(cache.matches(original, 0x202ca, 0x12, hash));
    assert(cache.matches(original, 0x202ca, 0x12, hash));
    assert(!cache.matches(original, 0x202ca, 0x12, std::string(64, '0')));
    auto modified = original;
    const auto byte = modified.read_linear_range(0x202ca, 1);
    assert(byte && modified.apply({"clock-code-cache-mutation", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202ca}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*byte)[0] ^ 1U)}}}).accepted);
    assert(!cache.matches(modified, 0x202ca, 0x12, hash));
    assert(cache.matches(original, 0x202ca, 0x12, hash));
    assert(!cache.matches(original, 0x202ca, 257, hash));
}
} // namespace eon::test
