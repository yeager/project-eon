#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <cstdint>
#include <string_view>
#include <span>
#include <vector>

struct SDL_Renderer;

namespace eon {

// Renderer-independent, transparent UTF-8 raster for explicitly localized
// presentation. Original game pixels are never read or modified here.
struct UnicodeTextRaster {
    int width = 0, height = 0;
    std::vector<std::uint8_t> rgba;
};

struct UnicodeTextRasterRequest {
    std::string_view utf8;
    std::uint32_t rgba;
};

// Open the reviewed font bundle once for a bounded set of presentation labels.
[[nodiscard]] std::optional<std::vector<UnicodeTextRaster>> rasterize_unicode_text_batch(
    const std::filesystem::path& font_directory, std::span<const UnicodeTextRasterRequest> requests,
    int font_size);

[[nodiscard]] std::optional<UnicodeTextRaster> rasterize_unicode_text(
    const std::filesystem::path& font_directory, std::string_view utf8,
    int font_size, std::uint32_t rgba);

// Renderer-only launcher text. It consumes Project Eon's bundled UI font
// assets and has no connection to original game media or in-game text.
class UnicodeTextRenderer {
public:
    static std::unique_ptr<UnicodeTextRenderer> create(SDL_Renderer* renderer,
        const std::filesystem::path& font_directory);
    ~UnicodeTextRenderer();

    UnicodeTextRenderer(const UnicodeTextRenderer&) = delete;
    UnicodeTextRenderer& operator=(const UnicodeTextRenderer&) = delete;

    [[nodiscard]] bool draw(float x, float y, std::string_view utf8) const;
    [[nodiscard]] bool draw_heading(float x, float y, std::string_view utf8) const;
    // Wrap at the supplied pixel width and center the resulting text
    // vertically in the available height.
    [[nodiscard]] bool draw_wrapped(float x, float y, int width, int height,
        std::string_view utf8) const;

private:
    UnicodeTextRenderer(void* engine, void* font, std::vector<void*> fallback_fonts);
    [[nodiscard]] bool draw_with_font(float x, float y, std::string_view utf8, void* font,
        bool heading = false, int wrap_width = 0, int available_height = 0) const;
    void* engine_ = nullptr;
    void* font_ = nullptr;
    std::vector<void*> fallback_fonts_;
    void* heading_font_ = nullptr;
    std::vector<void*> heading_fallback_fonts_;
};

} // namespace eon
