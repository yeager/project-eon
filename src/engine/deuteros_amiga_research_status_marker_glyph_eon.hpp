#pragma once

#include "engine/deuteros_amiga_research_status_marker_eon.hpp"

namespace eon {
struct DeuterosResearchMarkerGlyphEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t cursor = 0, next_glyph = 0, stop_before_address = 0;
};

// $1fa6a handles the $08 line control. The next printable byte
// remains pending, so presentation requires its own localized text path.
[[nodiscard]] inline DeuterosResearchMarkerGlyphEon advance_deuteros_research_marker_line(
    const DeuterosAmigaResearchStatusMarkerEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchMarkerGlyphEon result;
    result.error = "Deuteros Research marker line lacks its owned stream or cursor";
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.stop_before_address != 0x1fa08
        || (previous.stream != 0x1cd88 && previous.stream != 0x1ce33 && previous.stream != 0x1ce2d)
        || previous.next_glyph != previous.stream + 7U
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x1fa6a, 0x3a, "c9f17dec1938ce97f335145ae2a2808e3d304a7cc79d4a704deaae0401968bc8")
        || !matches_deuteros_research_descriptor_stream(memory, previous.stream, false)
        || (previous.stream == 0x1cd88
            ? !matches(memory, previous.next_glyph, 2, "31b0a2aa6b56ac02df3dd163da0775ded406addcc9367fc25a7e7b885b3f2965")
            : previous.stream == 0x1ce33
                ? !matches(memory, previous.next_glyph, 2, "d888cef627ee1175f77b7e079984cb4d58880dda2d13e0be3cf6729e65b239cc")
                : !matches(memory, previous.next_glyph, 2, "5ac4d5d4c2d31e896d7d75569c3386ac6154b70a494fa618a8975974269ef290")))
        return result;
    const auto saved = read(memory, 0x1f978, 4);
    if (!saved || *saved < graphics.display_base
        || static_cast<std::uint64_t>(*saved) + 0x140U >= static_cast<std::uint64_t>(graphics.display_base) + 0x1f40U)
        return result;
    const auto cursor = *saved + 0x140U;
    const auto applied = memory.apply({"deuteros-research-marker-line-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f978}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.cursor = cursor; result.next_glyph = previous.next_glyph + 1U; result.stop_before_address = 0x1fa08;
    result.accepted = true; result.error.clear();
    return result;
}
} // namespace eon
