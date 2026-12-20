#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_return_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusIndexedTextEntryEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t descriptor = 0, table_index = 0, stream = 0, stop_before_address = 0;
};

// $24dd0 calls $240ce, which selects a text stream using the descriptor's
// second byte. Admit only the original zero-index entry. The text parser
// and the subsequent status fields remain separate services.
[[nodiscard]] inline DeuterosAmigaProductionStatusIndexedTextEntryEon
advance_deuteros_amiga_production_status_indexed_text_entry(
    const DeuterosAmigaProductionStatusLayoutReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusIndexedTextEntryEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !previous.host_event_count || previous.branch != DeuterosAmigaProductionStatusLayoutBranchEon::indexed
        || previous.stop_before_address != 0x24dd0 || previous.status_word != 1 || previous.descriptor != 0x197c2
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19dc6, 2) != 1
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00 || read(memory, previous.descriptor + 1U, 1) != 0)
        return reject("Deuteros Production indexed text lacks its owned zero-index caller");
    if (!matches(memory, 0x24dd0, 0x22, "44efd56e605c17f61cddf6159f0523107cbc442963e5897280ef42fc203646a4")
        || !matches(memory, 0x240ce, 14, "dc95b1e696ac8eeeede405afafd66bf19f6546464e5a466ce98b0a512197b0f1")
        || !matches(memory, 0x1fefe, 0x24, "a8e13cba417578188ae1dd59561950cbdc2d35ae3687c80edb0d73f5f2c03761")
        || read(memory, 0x40b66, 2) != 0x156
        || !matches(memory, 0x40cbc, 3, "72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975"))
        return reject("Deuteros Production indexed text source differs");
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count; result.descriptor = previous.descriptor;
    result.table_index = 0; result.stream = 0x40cbc;
    // $1ff14 resolves the signed table displacement. Stop before the
    // text-control parser at $1ff1a, without claiming a render or return.
    result.stop_before_address = 0x1ff1a;
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon
