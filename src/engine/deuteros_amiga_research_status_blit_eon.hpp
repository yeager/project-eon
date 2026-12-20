#pragma once

#include "engine/deuteros_amiga_research_status_return_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchStatusBlitEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t selected_record = 0, source = 0, destination = 0, copied_bytes = 0;
    std::uint32_t stop_before_address = 0;
    bool eon_copied = false, original_execution_observed = false;
};

// $252b8 saves A1 around $2da4c; $252c0 restores it. The rectangle
// remains the one set at $25272. Stop before $252c2 calls the status
// update. All source bytes must still be owned.
[[nodiscard]] inline DeuterosAmigaResearchStatusBlitEon
advance_deuteros_amiga_research_status_blit_eon(
    const DeuterosAmigaResearchStatusReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchStatusBlitEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto selected = read(memory, 0x19dff, 1);
    if (!previous.accepted || !previous.eon_resolved || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.stop_before_address != 0x252b8 || !selected || !*selected || *selected > 16U
        || previous.selected_record != 0x19e54U + (*selected - 1U) * 0x28U
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x1f98c, 1) != 0
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || (graphics.display_base < 0x256c0U + 0x3640U
            && static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x256c0U)
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x2d9d8, 2) != 6 || read(memory, 0x2d9da, 2) != 24
        || read(memory, 0x2d9dc, 2) != 28 || read(memory, 0x2d9de, 2) != 124
        || !matches(memory, 0x252b8, 0xe, "9a631ca46c5585355ce6c13067b5d69cf5107291691219fa5cde868a6bb882f7")
        || !matches(memory, 0x2da4c, 0x56, "285e5e8bdb4e7b8aa34fc158465067924960fad52ce3c020b780d50b53ad849c"))
        return reject("Deuteros Research status blit lacks its owned caller, rectangle or selection");
    const auto bytes = memory.read_linear_range(0x256c0, 0x3640);
    if (!bytes) return reject("Deuteros Research status blit source is unowned");
    const auto destination = graphics.display_base + 0x3c6U;
    NativeRuntimeEffectBatch effects{"deuteros-research-status-blit-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    effects.effects.reserve(bytes->size());
    std::size_t cursor = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 124; ++row)
            for (std::uint32_t col = 0; col < 28; ++col)
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt,
                        destination + plane * 0x1f40U + row * 0x28U + col},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[cursor++]});
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.selected_record = previous.selected_record;
    result.source = 0x256c0;
    result.destination = destination;
    result.copied_bytes = 0x3640;
    result.stop_before_address = 0x252c2;
    result.eon_copied = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
