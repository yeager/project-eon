#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace eon {

// Keep UTF-8 code points intact when splitting long diagnostic values.
// Each page is rendered with wrapping in the large diagnostics body.
inline std::vector<std::string> diagnostic_text_pages(std::string_view text) {
    constexpr std::size_t codepoints_per_page = 160;
    constexpr std::size_t newlines_per_page = 7;
    std::vector<std::string> pages;
    std::size_t start = 0, pos = 0, count = 0, newlines = 0;
    while (pos < text.size()) {
        if (count == codepoints_per_page || (text[pos] == '\n' && newlines == newlines_per_page)) {
            pages.emplace_back(text.substr(start, pos - start));
            start = pos;
            count = 0;
            newlines = 0;
        }
        if (text[pos] == '\n') ++newlines;
        ++pos;
        while (pos < text.size() && (static_cast<unsigned char>(text[pos]) & 0xc0U) == 0x80U)
            ++pos;
        ++count;
    }
    if (start < pos || pages.empty()) pages.emplace_back(text.substr(start, pos - start));
    return pages;
}

} // namespace eon
