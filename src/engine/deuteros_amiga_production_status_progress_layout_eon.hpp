#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_eon.hpp"

namespace eon {

// Nonzero progress and status take the indexed layout branch. When the
// optional table is absent and the local selector differs, $24d7e falls
// through to the ordinary descriptor setup. The graphics decoder is separate.
[[nodiscard]] inline DeuterosAmigaProductionStatusLayoutEon
advance_deuteros_amiga_production_status_progress_layout(
    const DeuterosAmigaProductionStatusKnownTextEon& text,
    const DeuterosAmigaProductionStatusGraphicsEon& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusLayoutEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!text.accepted || !text.eon_rendered || text.original_execution_observed
        || !graphics.accepted || !graphics.eon_rendered || graphics.original_execution_observed
        || !text.generation || text.generation != graphics.generation || !text.selection_sequence
        || text.selection_sequence != graphics.selection_sequence || !text.host_event_count
        || text.host_event_count != graphics.host_event_count || text.stop_before_address != 0x24d06
        || text.d0 != 1 || text.d1 != 0x881 || text.call_target != 0x41966
        || graphics.stop_before_address != 0x24d0c || graphics.source != 0x6c762
        || graphics.copied_bytes != 1104 || read(memory, 0x1f974, 4) != text.cursor_after)
        return reject("Deuteros Production progress layout lacks its owned text/graphics");
    if (read(memory, 0x19d1e, 4) != 0x19dc6)
        return reject("Deuteros Production progress layout pointer differs");
    if (read(memory, 0x19dc9, 1) != 1 && read(memory, 0x19dc9, 1) != 6)
        return reject("Deuteros Production progress layout project differs");
    if (!read(memory, 0x19dc8, 1))
        return reject("Deuteros Production progress layout progress is zero");
    if (!matches(memory, 0x24d0c, 0x74, "7636e1dd4ab2c5abab8102cf727b41c4b773746ec309ac18698a3896020f9d0b")
        || !matches(memory, 0x24d80, 0x18, "ba75e8ad50f02fc4c2f3027556948b4dcba013ec6c0a55286ba6872970719979")
        || !matches(memory, 0x2e564, 0x18, "4dcfd1113e6448f495f2945521d7c457845f2fd4bf04fc0cf908a908070fb85b"))
        return reject("Deuteros Production progress layout source differs");
    const auto progress = *read(memory, 0x19dc8, 1);
    const auto table = read(memory, 0x12fe0, 4);
    if (table && *table) {
        // $24d2a indexes the loaded workspace, then $24d44 adds the
        // signed descriptor displacement. Admit only the first verified entry.
        const auto first = read(memory, *table, 2);
        const auto second = read(memory, *table + 0x42U, 2);
        if (progress != 1 || first != 0x40 || second != 0x11c
            || !matches(memory, *table + 0x15cU, 10,
                "acb07b3c6b4cc9a8a0639ca9b4e2a708ae5a0d54af8eaf44ce1a8fbbd5397e48"))
            return reject("Deuteros Production indexed progress descriptor differs");
        result.generation = text.generation; result.selection_sequence = text.selection_sequence;
        result.host_event_count = text.host_event_count; result.status_pointer = 0x19dc6;
        result.progress = progress; result.descriptor = *table + 0x15eU;
        result.d0 = 0x44; result.d1 = 4; result.d2_low = progress; result.a4 = result.descriptor;
        result.stop_before_address = 0x24d76;
        result.eon_applied = result.accepted = true;
        return result;
    }
    // $24d36 compares the decremented status with the local selector.
    if (!progress || read(memory, 0x2e564, 1) == 0)
        return reject("Deuteros Production progress layout requires another selector branch");
    const auto descriptor_word = progress + 0x6eU;
    const auto applied = memory.apply({"deuteros-production-progress-layout-" + std::to_string(text.generation)
        + "-" + std::to_string(text.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x41652}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian, descriptor_word},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x41654}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x0004002c}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = text.generation; result.selection_sequence = text.selection_sequence;
    result.host_event_count = text.host_event_count; result.status_pointer = 0x19dc6;
    result.progress = progress; result.descriptor = 0x41652;
    result.d0 = 0x44; result.d1 = 4; result.d2_low = progress; result.a4 = 0x41654;
    result.stop_before_address = 0x24d98;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
