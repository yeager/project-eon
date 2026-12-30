#pragma once

#include "engine/deuteros_amiga_research_status_blit_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_detail_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchStatusMarkerEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t record = 0, stream = 0, next_glyph = 0, cursor = 0, foreground = 0, background = 0;
    std::uint32_t stop_before_address = 0;
    bool eon_applied = false, original_execution_observed = false;
};

// $252c2 calls $253ae, whose first call $254f8 selects two
// position streams and a palette index before drawing the status marker.
// Admit only their controls. The first visible glyph is still pending.
[[nodiscard]] inline DeuterosAmigaResearchStatusMarkerEon
advance_deuteros_amiga_research_status_marker_eon(
    const DeuterosAmigaResearchStatusBlitEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusMarkerEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto selected = read(memory, 0x19dff, 1);
    const auto stream = deuteros_research_descriptor_stream(memory);
    if (!previous.accepted || !previous.eon_copied || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.stop_before_address != 0x252c2 || previous.source != 0x256c0
        || previous.destination != graphics.display_base + 0x3c6U || previous.copied_bytes != 0x3640
        || !selected || !*selected || *selected > 16U
        || previous.selected_record != 0x19e54U + (*selected - 1U) * 0x28U
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x252c2, 4, "fafdf397a8d320e90d7df2ebdbc9df7e786b47b5ec285322589409257a764976")
        || !matches(memory, 0x253ae, 0x10, "fef623842326050bdc2180f2d9c22592f78160e62323fa95ddd907fba478f105")
        || !matches(memory, 0x254f8, 0x46, "a28d3cd37e712af82d0bac74d9f7e081489b14484c192af449fdb095458ed1ff")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1f9f6, 0x12, "22013e545e1a99d0fa1736a0554e341f1b0be368fbd515b4d300468e2a675e6a")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !stream || !matches_deuteros_research_descriptor_stream(memory, stream, false))
        return reject("Deuteros Research status marker lacks owned caller, stream or display");
    // $1fbce($75) resolves through the selected language table. Both
    // supported streams begin with the same position and colour controls.
    const auto controls = memory.read_linear_range(stream, 7);
    if (!controls || (*controls)[0] != 0x16 || (*controls)[1] != 7 || (*controls)[2] != 5
        || (*controls)[3] != 0x10 || (*controls)[4] != 13 || (*controls)[5] != 0x11)
        return reject("Deuteros Research status marker controls differ");
    constexpr std::uint32_t cursor = 0x256c0U + 5U * 0xa0U + 7U;
    if (graphics.display_byte_count != 0x7d00
        || !memory.read_linear_range(0x256c0, 0x3640))
        return reject("Deuteros Research marker cursor exceeds its owned display");
    NativeRuntimeEffectBatch effects{"deuteros-research-status-marker-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f8ecU + 13U * 8U);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.record = previous.selected_record;
    result.stream = stream;
    result.next_glyph = stream + 7U;
    result.cursor = cursor;
    result.foreground = 0x1f954;
    result.background = 0x1f8ec;
    result.stop_before_address = 0x1fa08;
    result.eon_applied = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
