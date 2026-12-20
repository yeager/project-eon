#pragma once

#include "launcher_text.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace eon {

// Coordinates and colors describe an admitted native text cell. The overlay
// is presentation-only and never writes to the original framebuffer.
struct SdlNativeTextRect {
    std::uint16_t x, y, width, height;
    bool operator==(const SdlNativeTextRect&) const = default;
};

struct SdlLocalizedTextLabel {
    std::string text;
    std::uint16_t x, y, width, height;
    std::uint32_t foreground, background;
    bool mask_only = false;
    std::optional<SdlNativeTextRect> occlusion = std::nullopt;
    // Optional native preimage for text drawn with a transparent background.
    // Indices are row-major and refer to background_palette.
    std::vector<std::uint8_t> background_indices{};
    std::array<std::uint32_t, 16> background_palette{};
    // EGA glyph words advance through the linear 80-byte scanline aperture.
    bool linear_scanlines = false;
    bool operator==(const SdlLocalizedTextLabel&) const = default;
};

struct SdlTextApertureSlice {
    unsigned x, y, width, height, source_x;
    bool operator==(const SdlTextApertureSlice&) const = default;
};

// Each slice maps a horizontal portion of the logical text cell back to
// the native framebuffer. EGA's linear writes carry into the next row.
[[nodiscard]] inline std::optional<std::vector<SdlTextApertureSlice>> sdl_text_aperture_slices(
    const SdlLocalizedTextLabel& label, unsigned width, unsigned height) {
    if (!width || !height || !label.width || !label.height || label.x >= width
        || label.y >= height || label.width > width || label.height > height - label.y)
        return std::nullopt;
    const unsigned first = std::min<unsigned>(label.width, width - label.x);
    if (first < label.width && (!label.linear_scanlines || label.height >= height - label.y))
        return std::nullopt;
    std::vector<SdlTextApertureSlice> slices{{label.x, label.y, first, label.height, 0}};
    if (first < label.width)
        slices.push_back({0, static_cast<unsigned>(label.y) + 1U,
            static_cast<unsigned>(label.width) - first, label.height, first});
    return slices;
}

class SdlLocalizedTextOverlay {
public:
    SdlLocalizedTextOverlay() = default;
    SdlLocalizedTextOverlay(const SdlLocalizedTextOverlay&) = delete;
    SdlLocalizedTextOverlay& operator=(const SdlLocalizedTextOverlay&) = delete;
    ~SdlLocalizedTextOverlay() { clear(); }

    void clear() {
        for (auto& item : textures_) SDL_DestroyTexture(item.texture);
        textures_.clear();
        failed_labels_.clear();
        failed_fonts_.clear();
        renderer_ = nullptr;
        fonts_.clear();
    }

    // The caller supplies only labels whose localized presentation differs
    // from the native spelling. A failed raster still covers the old text,
    // preventing an untranslated label from appearing in its place.
    [[nodiscard]] bool draw(SDL_Renderer* renderer, const SDL_FRect& viewport,
        unsigned native_width, unsigned native_height, const std::filesystem::path& fonts,
        std::span<const SdlLocalizedTextLabel> labels) {
        if (!renderer || !native_width || !native_height || labels.size()>64) return false;
        for (const auto& label : labels)
            if (!sdl_text_aperture_slices(label, native_width, native_height)
                || (!label.background_indices.empty()
                    && (label.background_indices.size() != static_cast<std::size_t>(label.width) * label.height
                        || std::ranges::any_of(label.background_indices, [](auto index) { return index >= 16; }))))
                return false;
        if (renderer_ != renderer || fonts_ != fonts) {
            clear();
            renderer_ = renderer;
            fonts_ = fonts;
        }
        const auto find = [&](const SdlLocalizedTextLabel& label) {
            return std::find_if(textures_.begin(),textures_.end(),[&](const auto& item) {
                return item.text==label.text && item.color==label.foreground;
            });
        };
        // Bound the cache over long sessions and language changes.
        if (textures_.size()+labels.size()>256) {
            clear();
            renderer_ = renderer;
            fonts_ = fonts;
        }
        std::vector<UnicodeTextRasterRequest> requests;
        std::vector<const SdlLocalizedTextLabel*> missing;
        for (const auto& label : labels) {
            if (label.mask_only || label.text.empty()) continue;
            if (find(label)!=textures_.end()) continue;
            if (std::ranges::any_of(missing,[&](const auto* other) {
                return other->text==label.text && other->foreground==label.foreground;
            })) continue;
            missing.push_back(&label);
            requests.push_back({label.text,label.foreground});
        }
        bool ready=true;
        if (!missing.empty()) {
            const bool already_failed=failed_fonts_==fonts
                && std::ranges::equal(failed_labels_,labels);
            const auto rasters=already_failed ? std::nullopt
                : rasterize_unicode_text_batch(fonts,requests,16);
            if (!rasters) ready=false;
            else for (std::size_t i=0;i<missing.size();++i) {
                const auto& raster=(*rasters)[i];
                auto* texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,
                    SDL_TEXTUREACCESS_STATIC,raster.width,raster.height);
                if (!texture || !SDL_UpdateTexture(texture,nullptr,raster.rgba.data(),raster.width*4)
                    || !SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND)
                    || !SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_LINEAR)) {
                    if (texture) SDL_DestroyTexture(texture);
                    ready=false;
                    continue;
                }
                textures_.push_back({missing[i]->text,missing[i]->foreground,texture,
                    raster.width,raster.height});
            }
            if (!ready) {
                failed_labels_.assign(labels.begin(),labels.end());
                failed_fonts_=fonts;
            } else {
                failed_labels_.clear();
                failed_fonts_.clear();
            }
        }
        Uint8 red=0,green=0,blue=0,alpha=255;
        SDL_GetRenderDrawColor(renderer,&red,&green,&blue,&alpha);
        const float sx=viewport.w/static_cast<float>(native_width);
        const float sy=viewport.h/static_cast<float>(native_height);
        for (const auto& label : labels) {
          const auto slices = sdl_text_aperture_slices(label, native_width, native_height);
          for (const auto& slice : *slices) {
            const SDL_FRect cell{viewport.x+static_cast<float>(slice.x)*sx,
                viewport.y+static_cast<float>(slice.y)*sy,
                static_cast<float>(slice.width)*sx,static_cast<float>(slice.height)*sy};
            std::array<SDL_FRect,4> pieces{cell};
            std::size_t piece_count=1;
            if (label.occlusion) {
                const auto& o=*label.occlusion;
                const float l=std::max(cell.x,viewport.x+o.x*sx);
                const float t=std::max(cell.y,viewport.y+o.y*sy);
                const float r=std::min(cell.x+cell.w,viewport.x+(o.x+o.width)*sx);
                const float b=std::min(cell.y+cell.h,viewport.y+(o.y+o.height)*sy);
                if (l<r && t<b) {
                    piece_count=0;
                    if (t>cell.y) pieces[piece_count++]={cell.x,cell.y,cell.w,t-cell.y};
                    if (b<cell.y+cell.h) pieces[piece_count++]={cell.x,b,cell.w,cell.y+cell.h-b};
                    if (l>cell.x) pieces[piece_count++]={cell.x,t,l-cell.x,b-t};
                    if (r<cell.x+cell.w) pieces[piece_count++]={r,t,cell.x+cell.w-r,b-t};
                }
            }
            const auto set_color = [&](const std::uint32_t color) {
                SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(color >> 24U),
                    static_cast<Uint8>(color >> 16U), static_cast<Uint8>(color >> 8U),
                    static_cast<Uint8>(color));
            };
            if (label.background_indices.empty()) {
                set_color(label.background);
                for (const auto& piece : std::span(pieces).first(piece_count))
                    SDL_RenderFillRect(renderer, &piece);
            } else {
                // Restore the pre-glyph pixels in horizontal runs. This also
                // preserves detailed backgrounds behind translated text.
                std::array<std::vector<SDL_FRect>, 16> runs;
                for (unsigned y = 0; y < label.height; ++y) {
                    unsigned x = 0;
                    while (x < slice.width) {
                        const auto index = label.background_indices[y * label.width + slice.source_x + x];
                        const auto start = x++;
                        while (x < slice.width
                            && label.background_indices[y * label.width + slice.source_x + x] == index) ++x;
                        const SDL_FRect run{cell.x + static_cast<float>(start) * sx,
                            cell.y + static_cast<float>(y) * sy, static_cast<float>(x - start) * sx, sy};
                        for (const auto& piece : std::span(pieces).first(piece_count)) {
                            const float l = std::max(run.x, piece.x), t = std::max(run.y, piece.y);
                            const float r = std::min(run.x + run.w, piece.x + piece.w);
                            const float b = std::min(run.y + run.h, piece.y + piece.h);
                            if (l < r && t < b) runs[index].push_back({l, t, r - l, b - t});
                        }
                    }
                }
                for (std::size_t index = 0; index < runs.size(); ++index) {
                    if (runs[index].empty()) continue;
                    set_color(label.background_palette[index]);
                    SDL_RenderFillRects(renderer, runs[index].data(), static_cast<int>(runs[index].size()));
                }
            }
            if (label.mask_only) continue;
            if (label.text.empty()) { ready=false; continue; }
            const auto item=find(label);
            if (item==textures_.end()) { ready=false; continue; }
            const float scale=std::min(static_cast<float>(label.width)/static_cast<float>(item->width),
                static_cast<float>(label.height)/static_cast<float>(item->height));
            const float w=static_cast<float>(item->width)*scale;
            const float h=static_cast<float>(item->height)*scale;
            const SDL_FRect text{cell.x-static_cast<float>(slice.source_x)*sx,
                cell.y+(label.height-h)*sy/2.0F,w*sx,h*sy};
            // Draw the complete texture under a clip. Cropping its floating
            // source rectangle separately for each piece changes sampling on
            // software renderers when the crop falls between texels.
            const bool had_clip = SDL_RenderClipEnabled(renderer);
            SDL_Rect old_clip{};
            if (had_clip && !SDL_GetRenderClipRect(renderer, &old_clip)) {
                ready = false;
                continue;
            }
            for (const auto& piece : std::span(pieces).first(piece_count)) {
                const float l=std::max(piece.x,text.x), t=std::max(piece.y,text.y);
                const float r=std::min(piece.x+piece.w,text.x+text.w);
                const float b=std::min(piece.y+piece.h,text.y+text.h);
                if (l>=r || t>=b) continue;
                int left = static_cast<int>(std::lround(l)), top = static_cast<int>(std::lround(t));
                int right = static_cast<int>(std::lround(r)), bottom = static_cast<int>(std::lround(b));
                if (had_clip) {
                    left = std::max(left, old_clip.x); top = std::max(top, old_clip.y);
                    right = std::min(right, old_clip.x + old_clip.w);
                    bottom = std::min(bottom, old_clip.y + old_clip.h);
                }
                if (left >= right || top >= bottom) continue;
                const SDL_Rect clip{left, top, right-left, bottom-top};
                if (!SDL_SetRenderClipRect(renderer, &clip)
                    || !SDL_RenderTexture(renderer,item->texture,nullptr,&text)) ready=false;
            }
            if (!SDL_SetRenderClipRect(renderer, had_clip ? &old_clip : nullptr)) ready=false;
          }
        }
        SDL_SetRenderDrawColor(renderer,red,green,blue,alpha);
        return ready;
    }

private:
    struct Texture {
        std::string text;
        std::uint32_t color;
        SDL_Texture* texture;
        int width,height;
    };
    std::vector<Texture> textures_;
    std::vector<SdlLocalizedTextLabel> failed_labels_;
    std::filesystem::path failed_fonts_;
    SDL_Renderer* renderer_ = nullptr;
    std::filesystem::path fonts_;
};

} // namespace eon
