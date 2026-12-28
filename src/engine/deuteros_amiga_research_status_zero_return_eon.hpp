#pragma once

#include "engine/deuteros_amiga_research_status_return_eon.hpp"
#include <algorithm>

namespace eon {

struct DeuterosAmigaResearchStatusZeroReturnEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t cursor = 0, descriptor = 0, stop_before_address = 0;
};

// $252c6 is the zero-selection path. The first indexed stream contains
// only a colour control and terminator. The following caller positions
// the cursor and selects a palette before testing the owned descriptor.
[[nodiscard]] inline DeuterosAmigaResearchStatusZeroReturnEon
advance_deuteros_amiga_research_status_zero_return_eon(const DeuterosAmigaResearchStatusReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusZeroReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!previous.accepted || !previous.eon_resolved || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !previous.rendered_bars || previous.stop_before_address != 0x252c6 || previous.selected_record)
        return reject("Deuteros Research zero return lacks its owned caller");
    if (read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x19dff, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research zero return controls: status=" + std::to_string(read(memory, 0x19d24, 4).value_or(0xffffffffU))
            + " selection=" + std::to_string(read(memory, 0x19dff, 1).value_or(0xffffffffU))
            + " table=" + std::to_string(read(memory, 0x1f97c, 4).value_or(0xffffffffU))
            + " mode=" + std::to_string(read(memory, 0x1f98c, 1).value_or(0xffffffffU))
            + " mode2=" + std::to_string(read(memory, 0x1f98e, 1).value_or(0xffffffffU))
            + " display=" + std::to_string(read(memory, 0x1f168, 4).value_or(0xffffffffU))
            + " expected=" + std::to_string(graphics.display_base)
            + " size=" + std::to_string(graphics.display_byte_count));
    if (!matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1f9ae, 0x24, "018a392989b7d394b882876f2083c87992cd352fbd5dcecf267cfda97bdd3c43")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"))
        return reject("Deuteros Research zero return lacks its owned code");
    const auto word = read(memory, 0x1c482U + 0x80U * 2U, 2);
    if (!word) return reject("Deuteros Research zero return stream table is unowned");
    const auto target = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*word);
    const bool french = read(memory, 0x1c5da, 2) == 0x0d0c;
    if ((target != 0x1ce7f && target != 0x1cf52 && !(french && target == 0x1cf47))
        || !matches(memory, static_cast<std::uint32_t>(target), 3,
            "c1642c92374a3be5d8837e87b7ad7807fd3846e3cdf422daa5d27a1463504046"))
        return reject("Deuteros Research zero return stream differs");
    const auto descriptor_word = read(memory, 0x19dfc, 2);
    if (!descriptor_word) return reject("Deuteros Research zero return descriptor is unowned");
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + 0x27U * 0xa0U + 0x0dU) & 0xffffU);
    if (cursor != graphics.display_base + 0x27U * 0xa0U + 0x0dU)
        return reject("Deuteros Research zero return cursor crosses the display segment");
    using Width = MemoryTransferElementWidth;
    const auto applied = memory.apply({"deuteros-research-status-zero-return-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, 0x0d27},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.cursor = cursor;
    result.descriptor = *descriptor_word ? 0x197c2U + 0U : 0U;
    if (*descriptor_word) {
        const auto displacement = static_cast<std::uint16_t>((*descriptor_word - 1U) * 8U);
        result.descriptor = displacement & 0x8000U ? 0x197c2U - (0x10000U - displacement) : 0x197c2U + displacement;
    }
    result.stop_before_address = *descriptor_word ? 0x2530aU : 0x2532eU;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
