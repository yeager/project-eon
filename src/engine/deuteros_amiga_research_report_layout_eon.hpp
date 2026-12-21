#pragma once

#include "engine/deuteros_amiga_research_report_index_eon.hpp"

namespace eon {

struct DeuterosResearchReportRowEon {
    std::uint32_t address = 0, size = 0;
    std::uint8_t following_control = 0;
    std::string source_sha256;
};

struct DeuterosResearchReportLayoutEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, language_selector = 0, report_index = 0;
    std::vector<DeuterosResearchReportRowEon> rows;
};

// Inspect the exact admitted report stream without publishing its body.
// $08 advances a line; $00 separates the sender heading from the body
// and terminates the report. Rendering requires localized row receipts.
[[nodiscard]] inline DeuterosResearchReportLayoutEon
inspect_deuteros_research_report_layout(const DeuterosResearchDiskLoadEon& load,
    const DeuterosResearchReportIndexEon& index, const NativeRuntimeMemory& memory) {
    DeuterosResearchReportLayoutEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!load.accepted || !load.eon_read_completed || load.original_execution_observed
        || !index.accepted || index.original_execution_observed || index.project != load.project
        || index.heading_index != 0x180 || (index.report_index != 3 && index.report_index != 7)
        || index.stop_before_address != 0x37e20 || load.selector < 1 || load.selector > 3
        || load.destination != 0x29540 || load.byte_count != 0x2c00)
        return reject("Deuteros Research report layout lacks its indexed load");
    // Lengths and digests cover both zero controls and the final terminator.
    struct Stream { unsigned offset, size; const char* hash; };
    constexpr Stream streams[3][2] = {
        {{0x285, 374, "09e541de880cbce751fbd5494d0f6f50d8bd77a4a8a21dfe7d0edd0a44adaedd"},
         {0x7b8, 212, "aa808b79aee10d4443a7bcaa5c9095d767fe3805ce375dd615f4fb292efdb0a5"}},
        {{0x261, 358, "b1081818d6d4e63318a953bf2e3046e4f1a92159e87b1e7ef117a5c86b824dd3"},
         {0x765, 222, "b0dcf0a94d783f0b36ea45b136ef18e408d1299bcc9462115392e53b2ec39137"}},
        {{0x2d4, 428, "ee9c1ca67571702bbe70c04e2ac945f96a44b52310c92e86008466efa00eeb3d"},
         {0x862, 222, "403029c1f726bc3d7a1f882f3b2b3a9b65e5b44414457ee2f3fd43af516f0991"}}
    };
    const auto& stream = streams[load.selector - 1U][index.report_index == 3 ? 0 : 1];
    if (index.report_pointer != load.destination + stream.offset)
        return reject("Deuteros Research report pointer differs from the selected language");
    const auto bytes = memory.read_linear_range(index.report_pointer, stream.size);
    if (!bytes || to_hex(sha256(*bytes)) != stream.hash || bytes->back() != 0)
        return reject("Deuteros Research report source differs");
    std::vector<DeuterosResearchReportRowEon> rows;
    std::size_t start = 0;
    unsigned zeros = 0;
    for (std::size_t i = 0; i < bytes->size(); ++i) {
        const auto ch = (*bytes)[i];
        if (ch == 0 || ch == 8) {
            if (ch == 0) ++zeros;
            const auto part = std::span<const std::uint8_t>(*bytes).subspan(start, i - start);
            rows.push_back({index.report_pointer + static_cast<std::uint32_t>(start),
                static_cast<std::uint32_t>(part.size()), ch, to_hex(sha256(part))});
            start = i + 1U;
        } else if (ch < 0x20) return reject("Deuteros Research report contains an unsupported control");
    }
    if (zeros != 2 || start != bytes->size())
        return reject("Deuteros Research report terminators differ");
    result.project = load.project;
    result.language_selector = load.selector;
    result.report_index = index.report_index;
    result.rows = std::move(rows);
    result.accepted = true;
    return result;
}

} // namespace eon
