#pragma once

#include "engine/deuteros_amiga_news_bulletins_panel_draw_eon.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"
#include <algorithm>
#include <array>
#include <span>

namespace eon {

// A small Eon-owned snapshot of the admitted language copy. The original
// source lies in RAM later reused by the display. Capture before title
// execution, while both complete copies can still be verified.
struct DeuterosAmigaNewsReportCopyEonEvidence {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t selector = 0, source_address = 0, stream_size = 0;
    std::array<std::uint8_t, 2> table{};
    std::array<std::uint8_t, 20> stream{};
};

[[nodiscard]] inline DeuterosAmigaNewsReportCopyEonEvidence
capture_deuteros_amiga_news_report_copy(const DeuterosAmigaTrackdiskEonCheckpoint& disk,
                                       const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsReportCopyEonEvidence result;
    const bool french = disk.title_load_selector_value == 2;
    const auto copy = french ? 0x26cc0U : 0x29540U;
    const auto displacement = french ? 0x202bU : 0x20e5U;
    const std::uint32_t size = french ? 20U : 15U;
    const auto copy_hash = french
        ? "8a52f3c9e825611e2e62d7c441942c9834eafb756521a35972b30e56f680df93"
        : "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626";
    const auto table_hash = french
        ? "c13f23cc27f966a4eadfc9f7ec12cca444f402ccd543f973fb16a7b02b29be77"
        : "ba4e882fd7fa86c9e4a34b30abede5d53017ebaa539f98fbe1878816dad114eb";
    const auto stream_hash = french
        ? "386b14f14e06e01d6573d77e24e7490a17f78b3215bb86f4abe02be8e3c43bd5"
        : "4e96356be470c53d72ad32cffcf55d6ed479a0bbf7ad0833789aa1d4f08368e1";
    if (!disk.generation || (disk.title_load_selector_value != 2 && disk.title_load_selector_value != 3)
        || !disk.title_load_copy_staged_by_eon || disk.title_load_original_copy_observed
        || disk.title_load_copy_source_address != copy || disk.title_load_copy_destination_address != 0x1c482
        || disk.title_load_copy_bytes != 0x2880 || disk.title_load_copy_sha256 != copy_hash
        || !matches(memory, copy, 0x2880, copy_hash) || !matches(memory, 0x1c482, 0x2880, copy_hash)
        || !matches(memory, copy + 0x320U, 2, table_hash) || !matches(memory, copy + displacement, size, stream_hash)) {
        result.error = "Deuteros News report capture lacks the verified complete language copy";
        return result;
    }
    const auto table = memory.read_linear_range(copy + 0x320U, 2);
    const auto stream = memory.read_linear_range(copy + displacement, size);
    if (!table || !stream) { result.error = "Deuteros News report capture is unowned"; return result; }
    std::copy(table->begin(), table->end(), result.table.begin());
    std::copy(stream->begin(), stream->end(), result.stream.begin());
    result.generation = disk.generation;
    result.selector = disk.title_load_selector_value;
    result.source_address = copy;
    result.stream_size = size;
    result.accepted = true;
    return result;
}

struct DeuterosAmigaNewsBulletinsReportSourceEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t stream_address = 0, source_offset = 0, stream_size = 0;
    std::string_view text_key;
    bool eon_materialized = false, original_execution_observed = false, eon_existing_source = false;
};

// The original language copy precedes title execution. Eon has so far
// admitted individual selected entries as needed. Materialize this exact
// entry from the same owned disk copy without replacing live workspace.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsReportSourceEonResult
advance_deuteros_amiga_news_bulletins_report_source(
    const DeuterosAmigaNewsBulletinsPanelDrawEonResult& previous,
    const DeuterosAmigaNewsReportCopyEonEvidence& copy,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsReportSourceEonResult result;
    const bool french = copy.selector == 2;
    const auto displacement = french ? 0x202bU : 0x20e5U;
    const auto stream = 0x1c482U + displacement;
    const std::uint32_t size = french ? 20U : 15U;
    const auto stream_hash = french
        ? "386b14f14e06e01d6573d77e24e7490a17f78b3215bb86f4abe02be8e3c43bd5"
        : "4e96356be470c53d72ad32cffcf55d6ed479a0bbf7ad0833789aa1d4f08368e1";
    const auto original_hash = french
        ? "dce997dbf3b56c2f18d1069201c3de01972c63ec589dc0b6b2ecb63bc45364a4"
        : "5322fecfc92a5e3248a297a3df3eddfb9bd9049504272e4f572b87fa36d4b3bd";
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || previous.stop_before_address != 0x3966c || !graphics.generation || copy.generation != graphics.generation
        || !copy.accepted || (!french && copy.selector != 3)
        || copy.source_address != (french ? 0x26cc0U : 0x29540U)
        || copy.stream_size != size || read(memory, 0x1f97c, 4) != 0x1c482) {
        result.error = "Deuteros News report selected-copy ownership differs"
            + std::string(" generation=") + std::to_string(copy.generation)
            + " graphics=" + std::to_string(graphics.generation)
            + " selector=" + std::to_string(copy.selector)
            + " source=" + std::to_string(copy.source_address)
            + " captured=" + std::to_string(copy.accepted)
            + " table=" + std::to_string(read(memory, 0x1f97c, 4).value_or(0xffffffffU));
        return result;
    }
    if (!matches(memory, 0x3966c, 0x12, "639ff39f5c33cdc768ce80af4b89a111f3f73fae2bb825262f4736ae99108307")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")) {
        result.error = "Deuteros News report caller or dispatcher differs"; return result;
    }
    const auto source_table_hash = french
        ? "c13f23cc27f966a4eadfc9f7ec12cca444f402ccd543f973fb16a7b02b29be77"
        : "ba4e882fd7fa86c9e4a34b30abede5d53017ebaa539f98fbe1878816dad114eb";
    if (to_hex(sha256(copy.table)) != source_table_hash
        || to_hex(sha256(std::span(copy.stream).first(size))) != stream_hash) {
        result.error = "Deuteros News report captured-copy bytes differ";
        return result;
    }
    const bool already_selected = read(memory, 0x1c7a2, 2) == displacement
        && matches(memory, stream, size, stream_hash);
    const bool original = matches(memory, 0x1c7a2, 2,
            "4c491590699226dc0a50c4289b075a1c343ce2a068886a3bc467fedb7614540b")
        && matches(memory, stream, size, original_hash);
    if (!already_selected && !original) {
        result.error = "Deuteros News report destination has changed outside the selected copy"; return result;
    }
    if (!already_selected) {
        NativeRuntimeEffectBatch effects{"deuteros-news-report-source-" + std::to_string(graphics.generation)
            + "-" + std::to_string(previous.selection_sequence), true, {}};
        const auto add = [&effects](std::uint32_t address, std::uint8_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, value});
        };
        for (std::uint32_t i = 0; i < 2; ++i) add(0x1c7a2U + i, copy.table[i]);
        for (std::uint32_t i = 0; i < size; ++i) add(stream + i, copy.stream[i]);
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.selection_sequence = previous.selection_sequence;
    result.stream_address = stream;
    result.source_offset = french ? 0x15432U : 0x17d6cU;
    result.stream_size = size;
    result.text_key = french ? "deuteros.amiga.news.report-french" : "deuteros.amiga.news.report-german";
    result.eon_materialized = true;
    result.accepted = true;
    return result;
}

} // namespace eon
