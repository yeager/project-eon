#pragma once

#include "engine/deuteros_amiga_production_status_indexed_text_entry_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusIndexedFirstGlyphCallEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t cursor = 0, stream = 0, glyph = 0, return_address = 0, stop_before_address = 0;
};

// Resolve the first high nibble and the call at $1ff50. The glyph service
// has not run and no display or parser memory is changed here.
[[nodiscard]] inline DeuterosAmigaProductionStatusIndexedFirstGlyphCallEon
advance_deuteros_amiga_production_status_indexed_first_glyph_call(
    const DeuterosAmigaProductionStatusIndexedTextEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusIndexedFirstGlyphCallEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto cursor = read(memory, 0x1f974, 4);
    if (!entry.accepted || !entry.eon_resolved || entry.original_execution_observed
        || !entry.generation || entry.generation != graphics.generation || !entry.selection_sequence
        || !entry.host_event_count || entry.descriptor != 0x197c2 || entry.table_index != 0
        || entry.stream != 0x40cbc || entry.stop_before_address != 0x1ff1a
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19dc6, 2) != 1
        || read(memory, 0x197c3, 1) != 0 || !cursor || *cursor < graphics.display_base
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || *cursor - graphics.display_base >= 0x1f40U)
        return reject("Deuteros Production indexed glyph lacks its owned caller");
    if (!matches(memory, 0x1ff1a, 0xa6, "b48895dd4d1316b78da60339f46cb765614edddbd67c6336c70a425648290723")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x40cbc, 3, "72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"))
        return reject("Deuteros Production indexed glyph source differs");
    const auto first = read(memory, entry.stream, 1);
    if (!first) return reject("Deuteros Production indexed glyph stream is unowned");
    const auto nibble = *first >> 4U;
    if (nibble <= 1U) return reject("Deuteros Production indexed glyph is a control");
    const auto mapped = read(memory, 0x1fedeU + nibble, 1);
    if (!mapped || *mapped < 0x40U || *mapped > 0x7eU)
        return reject("Deuteros Production indexed glyph mapping differs");
    result.generation = entry.generation; result.selection_sequence = entry.selection_sequence;
    result.host_event_count = entry.host_event_count; result.cursor = *cursor; result.stream = entry.stream;
    result.glyph = *mapped - 0x20U; result.return_address = 0x1ff54; result.stop_before_address = 0x1fbe6;
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon
