#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// The producer must establish the actual return to $223de. In particular,
// completing the News panel fill alone does not establish that return.
struct DeuterosAmigaEarthCityActionFrame {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    bool eon_returned = false, original_execution_observed = false;
};

struct DeuterosAmigaNewsModeReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, stream_target = 0;
    std::uint32_t value = 0, detail = 0;
    bool cache_updated = false, original_execution_observed = false;
};

// $223de calls $20aa6. Mode 9 selects $177 via the default
// $20b30 arithmetic. Stop before the $ac stream on a changed cache;
// an unchanged cache returns directly to $223e4.
[[nodiscard]] inline DeuterosAmigaNewsModeReturnEonResult
advance_deuteros_amiga_news_mode_return(const DeuterosAmigaEarthCityActionFrame& caller,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsModeReturnEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!caller.eon_returned || caller.original_execution_observed || !caller.generation
        || !caller.host_event_count || caller.generation != graphics.generation
        || caller.stop_before_address != 0x223de
        || read(memory, 0x1be86, 1) != 9 || read(memory, 0x222be, 1) != 0
        || !matches(memory, 0x223de, 0x12, "1ce1a9b34b365e64b85f9dc961c634d9ddbd1525c6dc56f46ef080115117ee4a")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || read(memory, 0x1f97c, 4) != 0x1c482)
        return reject("Deuteros News mode lacks its owned return or source");
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
    const auto first_offset = read(memory, 0x1c5da, 2);
    // The $ac entry is read only after the selected language copy. The
    // $17b entry is not consumed by this changed-cache path.
    const bool owned_dispatch = first_offset && (
        *first_offset == 0x0d22U
        || matches(memory, 0x1c5da, 2, "a0e97c769a9280a892bf809b69765cfa76a5d8f1527f450861a0337987df0ceb")
        || matches(memory, 0x1c5da, 2, "748c1e1c091a5101c4e86c6019cafd6cdcb9b9262a32698d36718514aeabff68")
        || matches(memory, 0x1c5da, 2, "184e3ca30b9465af20315d48b2482d28746b2dc750dc48fedb38c579f94082e2"));
    if (!value || !detail || !cached_value || !cached_detail || !owned_dispatch)
        return reject("Deuteros News mode cache or dispatch table is unowned");
    const auto next_value = 0x80000000U | *value;
    const auto next_detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    result.generation = caller.generation;
    result.host_event_count = caller.host_event_count;
    result.value = next_value;
    result.detail = next_detail;
    result.stop_before_address = 0x223e4;
    if (*cached_value != next_value || *cached_detail != next_detail) {
        const auto applied = memory.apply({"deuteros-news-mode-return-"
            + std::to_string(caller.generation) + "-" + std::to_string(caller.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_detail}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.cache_updated = true;
        result.stream_target = static_cast<std::uint32_t>(0x1c482 + static_cast<std::int16_t>(*first_offset));
        result.stop_before_address = 0x1fb9a;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
