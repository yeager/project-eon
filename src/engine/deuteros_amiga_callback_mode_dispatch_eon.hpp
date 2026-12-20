#pragma once

#include "engine/deuteros_amiga_callback_mode_branch_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackModeDispatchEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0, stream_address = 0, table_address = 0;
    std::uint16_t table_offset = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackModeDispatchEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackModeDispatchEonCheckpoint checkpoint;
};

// Resolve the selected call's local prefix. The next helper is a boundary,
// and no return or helper effects are inferred.
[[nodiscard]] inline DeuterosAmigaCallbackModeDispatchEonResult
advance_deuteros_amiga_callback_mode_dispatch(
    const DeuterosAmigaCallbackModeBranchEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackModeDispatchEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_applied || !previous.generation
        || !matches(0x40552, 0x28, "9f5a7d833b23635f807271424275a29492d18103279b85157753f02b5ce148eb")) {
        result.error = "Deuteros title mode dispatch lacks its owned caller";
        return result;
    }
    auto& checkpoint = result.checkpoint;
    checkpoint.generation = previous.generation;
    if (previous.mode_word == 5 && previous.call_address == 0x40566 && previous.call_target == 0x36a8c) {
        if (!matches(0x36a8c, 6, "993e00de8b7d14007b60389b355a3efae7fd892bdd21f9a1c3490b0899ad4bf1")) {
            result.error = "Deuteros title mode helper lacks owned code"; return result;
        }
        checkpoint.stop_before_address = 0x201cc;
    } else if (previous.mode_word != 5 && previous.call_address == 0x4056e && previous.call_target == 0x1fb9a) {
        if (!matches(0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")) {
            result.error = "Deuteros title mode dispatcher lacks owned code"; return result;
        }
        const auto pointer = memory.read_linear_range(0x1f97c, 4);
        if (!pointer) { result.error = "Deuteros title mode table pointer is unowned"; return result; }
        std::uint32_t table = 0;
        for (const auto b : *pointer) table = (table << 8U) | b;
        // $4055c loads D0=5 before either branch. The dispatcher doubles it.
        if (table > 0xfffff3U) { result.error = "Deuteros title mode table exceeds memory"; return result; }
        const auto offset = memory.read_linear_range(table + 10U, 2);
        if (!offset) { result.error = "Deuteros title mode table entry is unowned"; return result; }
        const auto raw = static_cast<std::uint16_t>((std::uint16_t{(*offset)[0]} << 8U) | (*offset)[1]);
        const auto target = static_cast<std::int64_t>(table) + static_cast<std::int16_t>(raw);
        if (target < 0 || target > 0xffffff || !memory.read_linear_range(static_cast<std::uint32_t>(target), 1)) {
            result.error = "Deuteros title mode stream is unowned"; return result;
        }
        checkpoint.table_address = table; checkpoint.table_offset = raw;
        checkpoint.stream_address = static_cast<std::uint32_t>(target);
        checkpoint.stop_before_address = 0x1fbaa;
    } else {
        result.error = "Deuteros title mode dispatch does not match the selected call"; return result;
    }
    checkpoint.eon_applied = true; result.accepted = true;
    return result;
}

} // namespace eon
