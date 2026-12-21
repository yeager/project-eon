#pragma once

#include "engine/deuteros_amiga_nested_title_return_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedTitleRecordsEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source = 0x3f7fa, destination = 0x3f7c2, return_address = 0x20d32;
    std::uint16_t update_mask = 0, copied_bytes = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedTitleRecordsEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleRecordsEonCheckpoint checkpoint;
};

// Follow the local $3f7a8 tail call for the positive table entry and
// four set bits. The four ORs are represented by their final word value.
[[nodiscard]] inline DeuterosAmigaNestedTitleRecordsEonResult
advance_deuteros_amiga_nested_title_records(
    const DeuterosAmigaNestedTitleReturnEonCheckpoint& previous, NativeRuntimeMemory& memory,
    std::string_view scope = {}) {
    DeuterosAmigaNestedTitleRecordsEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto owned = [&memory](std::uint32_t address, std::size_t count) {
        return memory.read_linear_range(address, count).has_value();
    };
    if (!previous.eon_completed || !previous.generation || previous.stop_before_address != 0x20d2c
        || previous.call_target != 0x3f7a8
        || !matches(0x20d2c, 6, "3ae9f056e47c93fdd96ea96910bcd05db63b3813a433f62b214794d272c8211c")
        || !matches(0x3f7a8, 20, "2ed49faf9d9a87986b075890b247f699e89a8e9e1b2970eca7d9830bd952a9ed")
        || !matches(0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(0x3f7fa, 14, "3919d3c458799ed969fde892733ff1dc59c0007571d0202b5f5e69b5af91c54a")
        || !owned(0x3f77e, 2) || !owned(0x3f752, 1) || !owned(0x3f7c2, 56)) {
        result.error = "Deuteros nested title records lack their owned caller, branch or table";
        return result;
    }
    // Hover and dispatch OR individual low bits into the mask before the
    // Earth City call. $3f7b6 reloads D1=$0f, and $3fc20/$3fc46/
    // $3fc6c/$3fc92 OR all four bits. No upper bits are admitted.
    const auto mask = memory.read_linear_range(0x3f7be, 2);
    if (!mask || (*mask != std::vector<std::uint8_t>{0, 0}
        && !(scope == "-earth-city" && (*mask)[0] == 0 && (*mask)[1] <= 0x0f))) {
        result.error = "Deuteros nested title records have an unsupported prior mask";
        return result;
    }
    const auto source = memory.read_linear_range(0x3f7fa, 14);
    if (!source || (*source)[0] & 0x80U || (*source)[0] != 0 || (*source)[1] != 3
        || (*source)[2] != 0xf7 || (*source)[3] != 0xbc) {
        result.error = "Deuteros nested title records require the positive table entry";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-nested-title-records-" + std::to_string(previous.generation)
        + std::string(scope) + "-visit-" + std::to_string(memory.revision()),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f77e, MemoryTransferElementWidth::word, 0);
    add(0x3f752, MemoryTransferElementWidth::byte, 0);
    add(0x3f7be, MemoryTransferElementWidth::word, 0x0f);
    for (std::uint32_t slot = 0; slot < 4; ++slot)
        for (std::uint32_t byte = 0; byte < 14; ++byte)
            add(0x3f7c2U + slot * 14U + byte, MemoryTransferElementWidth::byte, (*source)[byte]);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.update_mask = 0x0f;
    result.checkpoint.copied_bytes = 56;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
