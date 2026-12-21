#pragma once
#include "engine/deuteros_amiga_research_turn_text_projection_eon.hpp"

namespace eon {
struct DeuterosResearchTurnStatusAfterLabelEon {
    bool accepted = false, original_execution_observed = false;
    std::uint32_t status = 0, previous = 0, stop_before_address = 0;
    std::string error;
};

// The terminated $4a stream returns through $25334 to $2534e.
// Update the cached status on change, or stop at the equal-status branch.
[[nodiscard]] inline DeuterosResearchTurnStatusAfterLabelEon advance_deuteros_research_turn_status_after_label(
    const DeuterosResearchTurnGlyphContinueEon& label,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnStatusAfterLabelEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto projection = deuteros_research_turn_text_projection(graphics, memory);
    if (!label.accepted || !label.terminated || label.original_execution_observed
        || label.stop_before_address != 0x1fa26 || label.glyph != 0 || !projection
        || label.stream + projection->glyph_count + 1U != label.next_stream
        || label.cursor_after != projection->position + projection->glyph_count
        || label.text_key != projection->text_key || read(memory, 0x19dfc, 2) != 0
        || !matches(memory, 0x2532c, 0x48, "fca0ad1664b47333c61d53d3101b26c023c76af2a4ce9254ba69c404937cd5d3")
        || !matches(memory, 0x2534e, 0x26, "461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return reject("Research status after label lacks its owned caller or source");
    const auto status = read(memory, 0x19dfe, 1), previous = read(memory, 0x19e01, 1);
    if (!status || !previous) return reject("Research status is unowned");
    out.status = *status; out.previous = *previous;
    if (*status != *previous) {
        const auto applied = memory.apply({"research-turn-status-after-label-" + std::to_string(memory.revision()),
            true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *status}}});
        if (!applied.accepted) return reject(applied.error);
        out.stop_before_address = 0x25298;
    } else if (*status == 2) out.stop_before_address = 0x25374;
    else {
        const auto applied = memory.apply({"research-turn-status-idle-" + std::to_string(memory.revision()),
            true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
        out.stop_before_address = 0x25372;
    }
    out.accepted = true;
    return out;
}
} // namespace eon
