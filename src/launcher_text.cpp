#include "launcher_text.hpp"
#include "platform/resource_paths.hpp"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <array>
#include <system_error>

namespace eon {
namespace {
constexpr std::array<std::string_view, 6> font_names{{
    "NotoSans-Regular.ttf", "NotoSansArabic-Regular.ttf",
    "NotoSansDevanagari-Regular.ttf", "NotoSansJP-Regular.otf",
    "NotoSansKR-Regular.otf", "NotoSansSC-Regular.otf",
}};
}

std::optional<std::vector<UnicodeTextRaster>> rasterize_unicode_text_batch(
    const std::filesystem::path& font_directory,
    const std::span<const UnicodeTextRasterRequest> requests, const int font_size) {
    if (requests.empty() || requests.size()>64 || font_size<8 || font_size>96
        || std::ranges::any_of(requests, [](const auto& request) {
            return request.utf8.empty() || request.utf8.size()>256;
        }) || !TTF_Init())
        return std::nullopt;
    struct Resources {
        std::array<TTF_Font*, font_names.size()> fonts{};
        TTF_TextEngine* engine=nullptr;
        TTF_Text* text=nullptr;
        SDL_Surface* surface=nullptr;
        ~Resources() {
            if (text) TTF_DestroyText(text);
            if (fonts[0]) TTF_ClearFallbackFonts(fonts[0]);
            for (auto* font : fonts) if (font) TTF_CloseFont(font);
            if (engine) TTF_DestroySurfaceTextEngine(engine);
            if (surface) SDL_DestroySurface(surface);
            TTF_Quit();
        }
    } resources;
    for (std::size_t i=0;i<font_names.size();++i) {
        const auto filename=sdl_resource_filename(font_directory/font_names[i]);
        resources.fonts[i]=TTF_OpenFont(filename.c_str(), static_cast<float>(font_size));
        if (!resources.fonts[i] || (i && !TTF_AddFallbackFont(resources.fonts[0],resources.fonts[i])))
            return std::nullopt;
    }
    resources.engine=TTF_CreateSurfaceTextEngine();
    if (!resources.engine) return std::nullopt;
    std::vector<UnicodeTextRaster> results;
    results.reserve(requests.size());
    for (const auto& request : requests) {
        const auto utf8=request.utf8;
        const auto rgba=request.rgba;
        resources.text=TTF_CreateText(resources.engine,resources.fonts[0],utf8.data(),utf8.size());
        if (!resources.text) return std::nullopt;
        if (utf8.find_first_of("\xD8\xD9\xDA\xDB") != std::string_view::npos
            && !TTF_SetTextDirection(resources.text,TTF_DIRECTION_RTL)) return std::nullopt;
        if ((utf8.find("\xE0\xA4") != std::string_view::npos
            || utf8.find("\xE0\xA5") != std::string_view::npos)
            && !TTF_SetTextScript(resources.text,TTF_StringToTag("Deva"))) return std::nullopt;
        if (!TTF_SetTextColor(resources.text,static_cast<Uint8>(rgba>>24U),
                static_cast<Uint8>(rgba>>16U),static_cast<Uint8>(rgba>>8U),static_cast<Uint8>(rgba)))
            return std::nullopt;
        int width=0,height=0;
        if (!TTF_GetTextSize(resources.text,&width,&height) || width<=0 || height<=0
            || width>2048 || height>256) return std::nullopt;
        resources.surface=SDL_CreateSurface(width,height,SDL_PIXELFORMAT_RGBA32);
        if (!resources.surface || !SDL_FillSurfaceRect(resources.surface,nullptr,
                SDL_MapSurfaceRGBA(resources.surface,0,0,0,0))
            || !TTF_DrawSurfaceText(resources.text,0,0,resources.surface)) return std::nullopt;
        UnicodeTextRaster result{width,height,{}};
        result.rgba.resize(static_cast<std::size_t>(width)*static_cast<std::size_t>(height)*4U);
        const auto* pixels=static_cast<const std::uint8_t*>(resources.surface->pixels);
        for (int y=0;y<height;++y)
            std::copy_n(pixels+static_cast<std::size_t>(y)*static_cast<std::size_t>(resources.surface->pitch),
                static_cast<std::size_t>(width)*4U,
                result.rgba.data()+static_cast<std::size_t>(y)*static_cast<std::size_t>(width)*4U);
        results.push_back(std::move(result));
        TTF_DestroyText(resources.text);
        resources.text=nullptr;
        SDL_DestroySurface(resources.surface);
        resources.surface=nullptr;
    }
    return results;
}

std::optional<UnicodeTextRaster> rasterize_unicode_text(
    const std::filesystem::path& font_directory, const std::string_view utf8,
    const int font_size, const std::uint32_t rgba) {
    const std::array requests{UnicodeTextRasterRequest{utf8,rgba}};
    auto result=rasterize_unicode_text_batch(font_directory,requests,font_size);
    if (!result) return std::nullopt;
    return std::move(result->front());
}

UnicodeTextRenderer::UnicodeTextRenderer(void* engine, void* font,
    std::vector<void*> fallback_fonts)
    : engine_(engine), font_(font), fallback_fonts_(std::move(fallback_fonts)) {
    // Keep a separate size so drawing the masthead never changes body text
    // metrics or invalidates its glyph cache.
    auto* heading = TTF_CopyFont(static_cast<TTF_Font*>(font_));
    if (!heading) return;
    TTF_ClearFallbackFonts(heading);
    if (!TTF_SetFontSize(heading, 30.0F)) {
        TTF_CloseFont(heading);
        return;
    }
    for (auto* fallback : fallback_fonts_) {
        auto* copy = TTF_CopyFont(static_cast<TTF_Font*>(fallback));
        if (!copy || !TTF_SetFontSize(copy, 30.0F) || !TTF_AddFallbackFont(heading, copy)) {
            if (copy) TTF_CloseFont(copy);
            TTF_ClearFallbackFonts(heading);
            TTF_CloseFont(heading);
            for (auto* opened : heading_fallback_fonts_)
                TTF_CloseFont(static_cast<TTF_Font*>(opened));
            heading_fallback_fonts_.clear();
            return;
        }
        heading_fallback_fonts_.push_back(copy);
    }
    heading_font_ = heading;
}

UnicodeTextRenderer::~UnicodeTextRenderer() {
    if (heading_font_) {
        TTF_ClearFallbackFonts(static_cast<TTF_Font*>(heading_font_));
        TTF_CloseFont(static_cast<TTF_Font*>(heading_font_));
    }
    for (auto* fallback : heading_fallback_fonts_) TTF_CloseFont(static_cast<TTF_Font*>(fallback));
    if (font_) TTF_ClearFallbackFonts(static_cast<TTF_Font*>(font_));
    for (auto* fallback : fallback_fonts_) TTF_CloseFont(static_cast<TTF_Font*>(fallback));
    if (font_) TTF_CloseFont(static_cast<TTF_Font*>(font_));
    if (engine_) TTF_DestroyRendererTextEngine(static_cast<TTF_TextEngine*>(engine_));
    TTF_Quit();
}

std::unique_ptr<UnicodeTextRenderer> UnicodeTextRenderer::create(SDL_Renderer* renderer,
    const std::filesystem::path& font_directory) {
    // The complete, explicitly ordered bundle is required. Never consult a
    // host font, because that would make a locale's glyph coverage dependent
    // on the workstation rather than on the reviewed package bytes.
    constexpr std::array<std::string_view, 6> names{{
        "NotoSans-Regular.ttf", "NotoSansArabic-Regular.ttf",
        "NotoSansDevanagari-Regular.ttf", "NotoSansJP-Regular.otf",
        "NotoSansKR-Regular.otf", "NotoSansSC-Regular.otf",
    }};
    if (!renderer) return {};
    for (const auto name : names) {
        std::error_code error;
        if (!std::filesystem::is_regular_file(font_directory / name, error) || error) return {};
    }
    if (!TTF_Init()) return {};
    auto* engine = TTF_CreateRendererTextEngine(renderer);
    const auto primary_filename = sdl_resource_filename(font_directory / names.front());
    auto* font = engine ? TTF_OpenFont(primary_filename.c_str(), 18.0F) : nullptr;
    if (!engine || !font) {
        if (font) TTF_CloseFont(font);
        if (engine) TTF_DestroyRendererTextEngine(engine);
        TTF_Quit();
        return {};
    }
    std::vector<void*> fallback_fonts;
    for (std::size_t index = 1; index < names.size(); ++index) {
        const auto fallback_filename = sdl_resource_filename(font_directory / names[index]);
        auto* fallback = TTF_OpenFont(fallback_filename.c_str(), 18.0F);
        if (!fallback || !TTF_AddFallbackFont(font, fallback)) {
            TTF_ClearFallbackFonts(font);
            if (fallback) TTF_CloseFont(fallback);
            for (auto* opened : fallback_fonts) TTF_CloseFont(static_cast<TTF_Font*>(opened));
            TTF_CloseFont(font);
            TTF_DestroyRendererTextEngine(engine);
            TTF_Quit();
            return {};
        }
        fallback_fonts.push_back(fallback);
    }
    return std::unique_ptr<UnicodeTextRenderer>(
        new UnicodeTextRenderer(engine, font, std::move(fallback_fonts)));
}

bool UnicodeTextRenderer::draw(float x, float y, std::string_view utf8) const {
    return draw_with_font(x, y, utf8, font_);
}

bool UnicodeTextRenderer::draw_heading(float x, float y, std::string_view utf8) const {
    return draw_with_font(x, y, utf8, heading_font_ ? heading_font_ : font_, true);
}

bool UnicodeTextRenderer::draw_wrapped(const float x, const float y, const int width,
    const int height, const std::string_view utf8) const {
    if (width <= 0 || height <= 0) return false;
    return draw_with_font(x, y, utf8, font_, false, width, height);
}

bool UnicodeTextRenderer::draw_with_font(float x, float y, std::string_view utf8, void* font,
    const bool heading, const int wrap_width, const int available_height) const {
    if (!engine_ || !font || utf8.empty()) return utf8.empty();
    auto* text = TTF_CreateText(static_cast<TTF_TextEngine*>(engine_),
        static_cast<TTF_Font*>(font), utf8.data(), utf8.size());
    if (!text) return false;
    if (heading) TTF_SetTextColor(text, 238, 188, 100, 255);
    // Arabic launcher strings need an explicit right-to-left shaping
    // direction: the base font is Latin and would otherwise default to LTR.
    // HarfBuzz remains responsible for glyph selection and joining.
    const auto first_arabic = utf8.find_first_of("\xD8\xD9\xDA\xDB") != std::string_view::npos;
    if (first_arabic) TTF_SetTextDirection(text, TTF_DIRECTION_RTL);
    // Devanagari's OpenType shaping requires the script tag when the base
    // font is Noto Sans rather than its Devanagari fallback.
    const auto devanagari = utf8.find("\xE0\xA4") != std::string_view::npos
        || utf8.find("\xE0\xA5") != std::string_view::npos;
    if (devanagari) TTF_SetTextScript(text, TTF_StringToTag("Deva"));
    float draw_y = y;
    if (wrap_width > 0) {
        int width = 0;
        int height = 0;
        if (!TTF_SetTextWrapWidth(text, wrap_width) || !TTF_GetTextSize(text, &width, &height)) {
            TTF_DestroyText(text);
            return false;
        }
        draw_y += static_cast<float>(std::max(0, available_height - height)) / 2.0F;
    }
    const bool drawn = TTF_DrawRendererText(text, x, draw_y);
    TTF_DestroyText(text);
    return drawn;
}

} // namespace eon
