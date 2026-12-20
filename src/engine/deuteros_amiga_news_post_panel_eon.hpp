#pragma once

#include "engine/deuteros_amiga_news_bulletins_report_source_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsPostPanelEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t stream_address = 0, stop_before_address = 0;
    std::uint16_t stream_index = 0;
    bool original_execution_observed = false;
};

// $3966c dispatches index $190 through $1fbce. The selected language
// copy supplies the table entry and stream; stop before the interpreter.
[[nodiscard]] inline DeuterosAmigaNewsPostPanelEonResult
advance_deuteros_amiga_news_post_panel(const DeuterosAmigaNewsBulletinsReportSourceEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsPostPanelEonResult result;
    const bool french = previous.text_key == "deuteros.amiga.news.report-french";
    const bool german = previous.text_key == "deuteros.amiga.news.report-german";
    const bool english = previous.text_key == "deuteros.amiga.news.report-english";
    const auto offset = english ? 0x1e9fU : french ? 0x202bU : 0x20e5U;
    const auto stream = 0x1c482U + offset;
    const auto size = english || french ? 20U : 15U;
    const auto hash = english ? "ed314292c41987cf9ed25802a910e4166e4247617a18aed56273687b355d7714" : french
        ? "386b14f14e06e01d6573d77e24e7490a17f78b3215bb86f4abe02be8e3c43bd5"
        : "4e96356be470c53d72ad32cffcf55d6ed479a0bbf7ad0833789aa1d4f08368e1";
    if (!previous.accepted || (english ? !previous.eon_existing_source : !previous.eon_materialized)
        || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || (!french && !german && !english)
        || previous.stream_address != stream || previous.stream_size != size
        || previous.source_offset != (english ? 0x79328U : french ? 0x15432U : 0x17d6cU)
        || read(memory, 0x1be86, 1) != 9 || read(memory, 0x1f97c, 4) != 0x1c482
        || !matches(memory, 0x3966c, 0x12, "639ff39f5c33cdc768ce80af4b89a111f3f73fae2bb825262f4736ae99108307")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || read(memory, 0x1c7a2, 2) != offset
        || !matches(memory, 0x1f9f6, 0x50, "fe492a31985d2dfd7596cacb2c0f4e6a17ff9bb8ce2e0f4e1c67c2ad6773afa6")
        || !matches(memory, stream, size, hash)) {
        result.error = "Deuteros News post-panel lacks its owned draw, dispatch or stream";
        return result;
    }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.stream_index = 0x190;
    result.stream_address = stream;
    result.stop_before_address = 0x1fbde;
    result.accepted = true;
    return result;
}

} // namespace eon
