#pragma once

#include "engine/deuteros_amiga_production_status_spacing_eon.hpp"

namespace eon {

// $16 positions the cursor. The following terminator returns through
// $1fb9a to $24cec; no printable byte or later text is interpreted.
[[nodiscard]] inline DeuterosAmigaProductionStatusPositionReturnEon
advance_deuteros_amiga_production_status_position_return(const DeuterosAmigaProductionStatusSpacingEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusPositionReturnEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const std::uint32_t stream_address = read(memory, 0x1c5da, 2) == 0x0d22 ? 0x1cee9U : 0x1ce24U;
    if (!previous.accepted || !previous.eon_rendered || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !previous.host_event_count || previous.glyph_count != 9 || previous.stream_next != stream_address + 17U
        || previous.stop_before_address != 0x1fa08 || read(memory, 0x1f974, 4) != previous.cursor_after
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, stream_address + 17U, 4, "9aef3a59abdccbfce8cb02ae28a8cc974a80b1665a22ef23fe1231ffe785c883")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x24cda, 0x32, "bf4749ba4f02f98d5845e897cbccf3b015886d05cdce7354d79aecd39972c5df"))
        return reject("Deuteros Production position return lacks its owned stream, caller or state");
    const auto bytes = memory.read_linear_range(previous.stream_next, 4);
    if (!bytes || (*bytes)[0] != 0x16U || (*bytes)[3] != 0)
        return reject("Deuteros Production position terminator differs");
    const auto offset = std::min<std::uint32_t>((*bytes)[2], 0x30U) * 0xa0U + (*bytes)[1];
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset || offset >= 0x1f40U)
        return reject("Deuteros Production position exceeds the display");
    const auto applied = memory.apply({"deuteros-production-status-position-return-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, cursor}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count;
    result.cursor = cursor;
    result.stream_next = previous.stream_next + 4U;
    result.stop_before_address = 0x24cec;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
