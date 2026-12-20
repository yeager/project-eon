#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// Validates the local scheduler-to-LoadView prefix only. The caller must pass
// the live scheduler plan; this does not establish a library return, a beam
// sample, or that a drawing buffer is the displayed View.
struct DeuterosAmigaSchedulerViewPrefixEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t view = 0, library = 0, call = 0, return_address = 0;
    std::uint16_t counter = 0;
    std::int16_t vector = 0;
    bool original_execution_observed = false;
};

template<class Plan>
[[nodiscard]] inline DeuterosAmigaSchedulerViewPrefixEon
validate_deuteros_amiga_scheduler_view_prefix_eon(
    const Plan& plan, std::uint64_t generation, const NativeRuntimeMemory& memory) {
    DeuterosAmigaSchedulerViewPrefixEon result;
    const auto reject = [&result](const char* reason) { result.error = reason; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t size, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, size);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t size) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, size);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!generation || plan.pending_read_instruction != 0x216d0
        || plan.pending_read_address != 0x21696 || plan.next_call_address != 0x216ee
        || plan.next_return_address != 0x216f2 || plan.next_vector != -0xde
        || plan.local_call_target != 0)
        return reject("Deuteros scheduler view is not at the selection boundary");
    // $214a2 calls $216d0 and returns at $214a8. The scheduler's
    // $2181c caller is a separate outer call, not the LoadView return.
    if (!matches(0x21380, 18, "3b0b67379661b92460531ee830ab58758883ccf83d5629345a63da7dd1c4eb53")
        || !matches(0x21430, 122, "ad42ac3884d93410bfbc0c51d4304956a39491c9ab3b79e8e0ba3c58a8e8182d")
        || !matches(0x216d0, 34, "7c319ba8ad1cc091e22888583653e0edb3657dd007626b4590ca3f000b550585")
        || !matches(0x216f2, 12, "3ee8aeaeb214bfb7cf210c7575043595d87340370ea8f85eda94eb51d53961a7"))
        return reject("Deuteros scheduler view caller code is unowned or changed");
    const auto counter = read(0x21696, 2);
    const auto library = read(0x12fec, 4);
    if (!counter || !library || *library <= 0xde || *library > 0xffffff || (*library & 1U))
        return reject("Deuteros scheduler view counter or library is unowned");
    result.generation = generation;
    result.counter = static_cast<std::uint16_t>(*counter);
    result.view = (*counter & 1U) ? 0x12f00 : 0x12e00;
    result.library = *library;
    result.call = 0x216ee;
    result.return_address = 0x216f2;
    result.vector = -0xde;
    result.accepted = true;
    return result;
}

} // namespace eon
