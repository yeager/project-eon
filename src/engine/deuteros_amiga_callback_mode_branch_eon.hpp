#pragma once

#include "engine/deuteros_amiga_callback_groups_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackModeBranchEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t copied_value = 0, call_address = 0, call_target = 0;
    std::uint16_t mode_word = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackModeBranchEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackModeBranchEonCheckpoint checkpoint;
};

// After the local title routine returns, $40552 copies the owned longword
// and selects a call from the live mode word. Neither call is executed here.
[[nodiscard]] inline DeuterosAmigaCallbackModeBranchEonResult
advance_deuteros_amiga_callback_mode_branch(
    const DeuterosAmigaCallbackGroupsEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackModeBranchEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_applied || !previous.generation || previous.groups != 8
        || previous.selections != 75 || previous.stop_before_address != 0x37386
        || !matches(0x4054c, 6, "f141f2171565cf61bc0e1be810056bc14ac1c89107bfc541449205f126f20637")
        || !matches(0x40552, 0x28, "9f5a7d833b23635f807271424275a29492d18103279b85157753f02b5ce148eb")) {
        result.error = "Deuteros title mode branch lacks its owned caller or code";
        return result;
    }
    const auto source = memory.read_linear_range(0x1378e, 4);
    const auto mode = memory.read_linear_range(0x4040e, 2);
    if (!source || !mode || !memory.read_linear_range(0x1c26c, 4)) {
        result.error = "Deuteros title mode branch lacks owned state";
        return result;
    }
    std::uint32_t value = 0;
    for (const auto b : *source) value = (value << 8U) | b;
    const auto mode_word = static_cast<std::uint16_t>((std::uint16_t{(*mode)[0]} << 8U) | (*mode)[1]);
    const auto applied = memory.apply({"deuteros-callback-mode-branch-"
        + std::to_string(previous.generation), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c26c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.copied_value = value;
    result.checkpoint.mode_word = mode_word;
    result.checkpoint.call_address = mode_word == 5 ? 0x40566 : 0x4056e;
    result.checkpoint.call_target = mode_word == 5 ? 0x36a8c : 0x1fb9a;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
