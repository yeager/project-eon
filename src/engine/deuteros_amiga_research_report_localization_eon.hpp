#pragma once

#include "engine/deuteros_amiga_research_report_layout_eon.hpp"

namespace eon {

// Semantic keys remain independent of the original line wrapping. Source
// bytes are borrowed from the admitted disk and never serialized here.
struct DeuterosResearchReportPartEon {
    std::string_view key;
    std::uint32_t first_row = 0, row_count = 0;
};

struct DeuterosResearchReportLocalizationPlanEon {
    bool accepted = false, presentation_ready = false;
    std::string error;
    std::uint32_t project = 0, report_index = 0;
    std::string english_source_sha256;
    std::array<DeuterosResearchReportPartEon, 3> parts{};
};

// The English source remains on the immutable original data disk. The
// other language streams are independently checked by the layout service.
// No translated body is admitted merely because its source was verified.
[[nodiscard]] inline DeuterosResearchReportLocalizationPlanEon
plan_deuteros_research_report_localization(const DeuterosResearchDiskLoadEon& load,
    const DeuterosResearchReportIndexEon& index, const NativeRuntimeMemory& memory,
    const DeuterosResearchMountedDiskEon& disk) {
    DeuterosResearchReportLocalizationPlanEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!disk.data_disk()) return reject("Deuteros Research localization requires the admitted data disk");
    const auto layout = inspect_deuteros_research_report_layout(load, index, memory);
    if (!layout.accepted) return reject(layout.error);
    const bool first = index.report_index == 3;
    const auto english = disk.range(first ? 0x26800U + 0x285U : 0x26800U + 0x7b8U,
        first ? 374U : 212U);
    const auto hash = first
        ? "09e541de880cbce751fbd5494d0f6f50d8bd77a4a8a21dfe7d0edd0a44adaedd"
        : "aa808b79aee10d4443a7bcaa5c9095d767fe3805ce375dd615f4fb292efdb0a5";
    if (!english || to_hex(sha256(*english)) != hash || layout.rows.size() < 6
        || layout.rows[0].following_control != 8 || layout.rows[1].following_control != 0
        || layout.rows[2].size != 0 || !layout.rows[3].size
        || layout.rows[4].size != 0)
        return reject("Deuteros Research localization source structure differs");
    result.project = index.project;
    result.report_index = index.report_index;
    result.english_source_sha256 = hash;
    result.parts = {{{"deuteros.amiga.special-report.sender-label", 0, 1},
        {"deuteros.amiga.special-report.sender", 3, 1},
        {first ? "deuteros.amiga.special-report.report-3" : "deuteros.amiga.special-report.report-7",
            5, static_cast<std::uint32_t>(layout.rows.size() - 5U)}}};
    result.accepted = true;
    // The catalog does not yet contain complete translations for the two
    // report bodies. Keep presentation closed until all three keys have
    // entries in every shipped catalog.
    return result;
}

} // namespace eon
