#pragma once

#include "engine/deuteros_amiga_production_status_layout_graphics_eon.hpp"

namespace eon {

// Project the position and palette setters, then resolve the saved status
// word. The indexed branch stops before its separate service call.
[[nodiscard]] inline DeuterosAmigaProductionStatusLayoutReturnEon
advance_deuteros_amiga_production_status_layout_return(
    const DeuterosAmigaProductionStatusLayoutGraphicsEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Branch = DeuterosAmigaProductionStatusLayoutBranchEon;
    DeuterosAmigaProductionStatusLayoutReturnEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_rendered || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !previous.host_event_count || previous.stop_before_address != 0x24d9e
        || !((previous.source == 0x6fe0e && previous.source_end == 0x70240)
            || (previous.source == 0x6f534 && previous.source_end == 0x6f6b0)
            || (previous.source == 0x6f6b0 && previous.source_end == 0x6fa01)
            || (previous.source == 0x6fa02 && previous.source_end == 0x6fe0e))
        || previous.copied_bytes != 1536
        || graphics.display_byte_count != 0x7d00 || previous.destination != graphics.display_base + 0x6e8U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x19d1e, 4) != 0x19dc6)
        return reject("Deuteros Production layout return lacks its owned display or caller");
    if (!matches(memory, 0x24d9e, 0x22, "27c9a52e42f00dca07a4b905b63f821cae633d36f92eefaf12b9cdc511a12faf")
        || !matches(memory, 0x24dc2, 0x14, "8dcf8f766574db75408863e816ddcce7b867e5de429da16e2a12da066165c2a3")
        || !matches(memory, 0x24df2, 8, "f040146a8da048547b49b13449429e6db04faec4429ac4ab816d42303e59ebda")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4"))
        return reject("Deuteros Production layout return code differs or is unowned");
    const auto word = read(memory, 0x19dc6, 2);
    if (!word) return reject("Deuteros Production layout return status is unowned");
    constexpr std::uint32_t offset = 0x27U * 4U * 0x28U + 0x1fU;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset)
        return reject("Deuteros Production layout return cursor crosses the display segment");
    using Width = MemoryTransferElementWidth;
    const auto applied = memory.apply({"deuteros-production-layout-return-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, 0x1f27},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count; result.cursor = cursor; result.status_word = *word;
    if (!*word) { result.branch = Branch::empty; result.stop_before_address = 0x24df4; }
    else if (*word & 0x8000U) { result.branch = Branch::high_bit; result.stop_before_address = 0x24dc0; }
    else {
        const auto displacement = static_cast<std::uint16_t>((*word - 1U) * 8U);
        result.branch = Branch::indexed;
        result.descriptor = displacement & 0x8000U ? 0x197c2U - (0x10000U - displacement) : 0x197c2U + displacement;
        result.stop_before_address = 0x24dd0;
    }
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
