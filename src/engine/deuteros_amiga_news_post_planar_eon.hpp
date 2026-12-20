#pragma once

#include "engine/deuteros_amiga_news_post_report_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsPostPlanarEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t cleared_address = 0, cleared_bytes = 0, stop_before_address = 0;
    bool original_execution_observed = false;
};

// $39692 sets the return callback and mode. The News selection sets
// $3939e, so $396bc selects the local display setup and buffer clear.
// The following text loop is a separate boundary.
[[nodiscard]] inline DeuterosAmigaNewsPostPlanarEonResult
advance_deuteros_amiga_news_post_planar(const DeuterosAmigaNewsPostReportEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsPostPlanarEonResult result;
    const auto matches_code = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x39692 || previous.copied_bytes != 192
        || read(memory, 0x3939e, 1) != 1
        || !matches_code(0x39692, 0x52, "a209972d2984177e5f6e9620d0d4b9662ada78b2a54911ec0ac3d3f86e7b67fc")
        || !matches_code(0x396bc, 0x28, "b9f0e2518de4d554e0a9a69a0456857f145eabaf1cd49f76095ceaf56443dc94")
        || !matches_code(0x2d3c0, 0x1e, "3cdf846af6f4dfe00808e1d180d60a87bf2f963694488dbb52201e0a3f0508fd")
        || !matches_code(0x2d498, 0x12, "9680a0bce8e0e1af69fe0b0bdaffe38a4ce5fdca6b8c208cc0f18e10fbe959f6")
        || !memory.read_linear_range(0x256c0, 0x7d00)) {
        result.error = "Deuteros News post-planar lacks its owned caller, branch or clear buffer";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-post-planar-"
        + std::to_string(graphics.generation) + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x222b2, MemoryTransferElementWidth::longword, 0x2214c);
    add(0x22d34, MemoryTransferElementWidth::word, 13);
    add(0x222a2, MemoryTransferElementWidth::longword, 0);
    // Both stores to $3940a precede its next read. Retain the final zero.
    add(0x3940a, MemoryTransferElementWidth::word, 0);
    add(0x1f98e, MemoryTransferElementWidth::byte, 1);
    add(0x1f994, MemoryTransferElementWidth::longword, 0x28);
    add(0x1f998, MemoryTransferElementWidth::longword, 0x1f40);
    for (std::uint32_t offset = 0; offset < 0x7d00; offset += 4)
        add(0x256c0U + offset, MemoryTransferElementWidth::longword, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.cleared_address = 0x256c0;
    result.cleared_bytes = 0x7d00;
    result.stop_before_address = 0x396ca;
    result.accepted = true;
    return result;
}

} // namespace eon
