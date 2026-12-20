#pragma once

#include "engine/deuteros_amiga_research_fourth_view_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchBufferBlitEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    bool eon_copied = false, original_execution_observed = false;
};

// $25272 sets the rectangle passed to $2da4c. A1 advances continuously
// through the live offscreen buffer, while A0 advances by the display stride
// and plane spacing. No original execution or initial buffer contents are
// inferred. Capture every owned source byte before committing any writes.
[[nodiscard]] inline DeuterosAmigaResearchBufferBlitEon
advance_deuteros_amiga_research_buffer_blit_eon(const DeuterosAmigaResearchFourthViewEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchBufferBlitEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    constexpr std::uint32_t source = 0x256c0, size = 28U * 124U * 4U;
    constexpr std::uint32_t offset = 24U * 0x28U + 6U;
    const auto destination = static_cast<std::uint64_t>(graphics.display_base) + offset;
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x78d5c || previous.source_end != 0x7926d || previous.output_bytes != 7680
        || previous.destination != graphics.display_base + 0xa90U || previous.stop_before_address != 0x25272
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || (graphics.display_base < source + size
            && static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > source)
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x25272, 0x2a, "7bef00d054bfcabb2905d2e3096de483121af2bd117cc1181346fef4fc4592a0")
        || !matches(memory, 0x2da4c, 0x56, "285e5e8bdb4e7b8aa34fc158465067924960fad52ce3c020b780d50b53ad849c"))
        return reject("Deuteros Research buffer blit lacks its owned caller or display");
    const auto bytes = memory.read_linear_range(source, size);
    if (!bytes) return reject("Deuteros Research buffer blit source is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-research-buffer-blit-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    effects.effects.reserve(size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x2d9d8, MemoryTransferElementWidth::word, 6);
    add(0x2d9da, MemoryTransferElementWidth::word, 24);
    add(0x2d9dc, MemoryTransferElementWidth::word, 28);
    add(0x2d9de, MemoryTransferElementWidth::word, 124);
    std::size_t cursor = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 124; ++row)
            for (std::uint32_t col = 0; col < 28; ++col)
                add(static_cast<std::uint32_t>(destination) + plane * 0x1f40U + row * 0x28U + col,
                    MemoryTransferElementWidth::byte, (*bytes)[cursor++]);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source = source;
    result.destination = static_cast<std::uint32_t>(destination);
    result.copied_bytes = size;
    result.stop_before_address = 0x25298;
    result.eon_copied = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
