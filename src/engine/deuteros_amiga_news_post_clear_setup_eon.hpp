#pragma once

#include "engine/deuteros_amiga_news_post_planar_terminator_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsPostClearSetupEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t a0 = 0, a1 = 0, a6 = 0, a2 = 0;
    std::array<std::uint32_t, 8> data{};
    std::int32_t vector_offset = 0;
    std::uint32_t stop_before_address = 0;
    bool original_execution_observed = false;
};

// $39738 enters a local graphics setup. The first library call is a
// separate boundary: record only the proven arguments and owned A6.
[[nodiscard]] inline DeuterosAmigaNewsPostClearSetupEonResult
advance_deuteros_amiga_news_post_clear_setup(
    const DeuterosAmigaNewsPostPlanarTerminatorEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsPostClearSetupEonResult result;
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || !graphics.generation || previous.generation != graphics.generation
        || previous.records_completed != 12 || previous.stop_before_address != 0x39738
        || read(memory, 0x3939e, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || !graphics.library_token || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x39738, 6, "f7ba04a95579a46db21ece2ba87bf5ab905892681cc29e7f50a8b89d377a3de3")
        || !matches(memory, 0x2e3f2, 0x34, "b67f392579fae32df5b2d3c8a58687d7df22e4652be17bbe4bf7c36f3bb29805")) {
        result.error = "Deuteros News post-clear setup lacks its owned caller or graphics base";
        return result;
    }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.a0 = 0x25620;
    result.a1 = 0x12e3a;
    result.a6 = graphics.library_token;
    result.data = {0, 0, 0x40, 0x39, 0xf0, 0x60, 0xc0, 0x0f};
    result.vector_offset = -0x1e;
    result.stop_before_address = 0x2e422;
    result.accepted = true;
    return result;
}

} // namespace eon
