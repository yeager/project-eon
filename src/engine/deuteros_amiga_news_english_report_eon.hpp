#pragma once

#include "engine/deuteros_amiga_news_bulletins_report_source_eon.hpp"

namespace eon {

// Selector 1 exits without copying a language table. Its report is already
// present in the original title workspace. Admit only the exact live entry.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsReportSourceEonResult
advance_deuteros_amiga_english_news_report_source(
    const DeuterosAmigaNewsBulletinsPanelDrawEonResult& previous,
    const DeuterosAmigaTrackdiskEonCheckpoint& disk,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsReportSourceEonResult result;
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || previous.stop_before_address != 0x3966c || !graphics.generation
        || disk.generation != graphics.generation || !disk.title_load_media_staged_by_eon
        || (!disk.title_load_selector_eon_read && !disk.title_load_selector_observed)
        || disk.title_load_selector_value != 1 || disk.title_load_copy_staged_by_eon
        || disk.title_load_original_copy_observed || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c7a2, 2) != 0x1e9f
        || !matches(memory, 0x1e321, 20, "ed314292c41987cf9ed25802a910e4166e4247617a18aed56273687b355d7714")
        || !matches(memory, 0x3966c, 0x12, "639ff39f5c33cdc768ce80af4b89a111f3f73fae2bb825262f4736ae99108307")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")) {
        result.error = "Deuteros English News report lacks its original selector-1 entry or caller";
        return result;
    }
    result.selection_sequence = previous.selection_sequence;
    result.stream_address = 0x1e321;
    result.source_offset = 0x79328;
    result.stream_size = 20;
    result.text_key = "deuteros.amiga.news.report-english";
    result.eon_existing_source = true;
    result.accepted = true;
    return result;
}

} // namespace eon
