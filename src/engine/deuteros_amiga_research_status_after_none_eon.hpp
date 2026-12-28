#pragma once

#include "engine/deuteros_amiga_research_status_none_eon.hpp"

namespace eon {
enum class DeuterosResearchAfterNonePath { restart_status, return_to_caller, status_marker };

struct DeuterosResearchAfterNoneEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    DeuterosResearchAfterNonePath path = DeuterosResearchAfterNonePath::return_to_caller;
    std::uint32_t status_pointer = 0, stop_before_address = 0;
};

// $2534e compares the current progress with the last displayed value.
// The changed path stores it and re-enters $25298. The unchanged value
// two reaches a separate marker service, which remains a boundary here.
[[nodiscard]] inline DeuterosResearchAfterNoneEon advance_deuteros_research_after_none(
    const DeuterosResearchStatusNoneEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchAfterNoneEon result;
    result.error = "Deuteros Research status comparison lacks its owned caller or state";
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const bool french = language == 0x0d0c;
    if (!previous.accepted || !previous.generation || previous.generation != graphics.generation
        || !previous.selection_sequence || (language != 0x0c33 && !german && !french)
        || previous.source_size != ((german || french) ? 5U : 8U)
        || (french && (previous.source_offset != 0x13a76U
            || previous.text_key != "deuteros.amiga.production.status-none-french"))
        || previous.cursor_after != previous.position + previous.source_size
        || read(memory, 0x1f974, 4) != previous.cursor_after
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x19dff, 1) != 0
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || !matches(memory, 0x2534e, 0x26, "461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return result;
    const auto progress = read(memory, 0x19dfe, 1);
    const auto displayed = read(memory, 0x19e01, 1);
    if (!progress || !displayed) return result;
    const bool changed = *progress != *displayed;
    const bool marker = !changed && *progress == 2;
    if (!marker) {
        const auto address = changed ? 0x19e01U : 0x1f98cU;
        const auto value = changed ? *progress : 0U;
        const auto applied = memory.apply({"deuteros-research-after-none-" + std::to_string(previous.generation)
            + "-" + std::to_string(previous.selection_sequence), true, {{1,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.status_pointer = 0x19dfc;
    result.path = changed ? DeuterosResearchAfterNonePath::restart_status
        : marker ? DeuterosResearchAfterNonePath::status_marker : DeuterosResearchAfterNonePath::return_to_caller;
    result.stop_before_address = changed ? 0x25298U : marker ? 0x25374U : 0x25372U;
    result.accepted = true;
    result.error.clear();
    return result;
}
} // namespace eon
