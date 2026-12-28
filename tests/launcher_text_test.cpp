#include "launcher_text.hpp"
#include "platform/sdl_localized_text_overlay.hpp"
#include "i18n.hpp"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <array>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

int main(int argc, char** argv) {
    assert(argc == 3);
    assert(SDL_Init(0));
    {
        eon::SdlLocalizedTextLabel wrapped{"", 576, 96, 96, 8, 0, 0};
        assert(!eon::sdl_text_aperture_slices(wrapped, 640, 200));
        wrapped.linear_scanlines = true;
        const auto slices = eon::sdl_text_aperture_slices(wrapped, 640, 200);
        assert(slices && slices->size() == 2);
        assert(((*slices)[0] == eon::SdlTextApertureSlice{576, 96, 64, 8, 0}));
        assert(((*slices)[1] == eon::SdlTextApertureSlice{0, 97, 32, 8, 64}));
        wrapped.y = 192;
        assert(!eon::sdl_text_aperture_slices(wrapped, 640, 200));
        wrapped.x = 0;
        wrapped.y = 192;
        assert(eon::sdl_text_aperture_slices(wrapped, 640, 200));
    }
    const auto fonts_directory=std::filesystem::path(argv[1]);
    assert(!eon::rasterize_unicode_text(fonts_directory,"",8,0xffffffff));
    assert(!eon::rasterize_unicode_text(fonts_directory,"THE SUN",97,0xffffffff));
    assert(!eon::rasterize_unicode_text(fonts_directory/"missing","THE SUN",12,0xffffffff));
    const std::array batch_requests{
        eon::UnicodeTextRasterRequest{"Earth",0xeebc64ff},
        eon::UnicodeTextRasterRequest{"\xE6\x97\xA5",0xabcdefFF}};
    const auto batch=eon::rasterize_unicode_text_batch(fonts_directory,batch_requests,12);
    assert(batch && batch->size()==2);
    const auto single=eon::rasterize_unicode_text(fonts_directory,"Earth",12,0xeebc64ff);
    assert(single && (*batch)[0].width==single->width && (*batch)[0].height==single->height
        && (*batch)[0].rgba==single->rgba);
    const std::array invalid_batch{eon::UnicodeTextRasterRequest{"",0xffffffff}};
    assert(!eon::rasterize_unicode_text_batch(fonts_directory,invalid_batch,12));
    for (const auto language : eon::supported_launcher_languages()) {
        const auto translator=eon::Translator::from_po_file(
            std::filesystem::path(argv[2])/(std::string(language)+".po"));
        const auto label=translator.translate("THE SUN");
        const auto raster=eon::rasterize_unicode_text(fonts_directory,label,12,0xeebc64ff);
        if (!raster) std::cerr << "Title raster unavailable: " << language << '\n';
        assert(raster && raster->width>0 && raster->height>0);
        assert(raster->rgba.size()==static_cast<std::size_t>(raster->width)*raster->height*4U);
        bool ink=false,transparent=false;
        for (std::size_t i=3;i<raster->rgba.size();i+=4) {
            ink|=raster->rgba[i]!=0;
            transparent|=raster->rgba[i]==0;
        }
        assert(ink && transparent);
        constexpr std::array<std::string_view, 5> game_labels{
            "Analysis:", "Terra incognita", "Probe required.", "Collating data.", "."};
        std::array<eon::UnicodeTextRasterRequest, game_labels.size()> requests{};
        for (std::size_t index = 0; index < game_labels.size(); ++index) {
            if (language != "en") assert(translator.has_translation(game_labels[index]));
            requests[index] = {translator.translate(game_labels[index]), 0xffffffff};
        }
        const auto game_rasters = eon::rasterize_unicode_text_batch(fonts_directory, requests, 12);
        assert(game_rasters && game_rasters->size() == game_labels.size());
    }
    auto* surface = SDL_CreateSurface(640, 200, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    assert(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
    assert(SDL_RenderClear(renderer));
    {
        eon::SdlLocalizedTextOverlay overlay;
        std::array labels{eon::SdlLocalizedTextLabel{"Earth",20,0,100,8,0xffffffff,0x112233ff}};
        const SDL_FRect viewport{0,0,640,200};
        {
            std::array wrapped{eon::SdlLocalizedTextLabel{"",576,96,96,8,0,0}};
            wrapped[0].linear_scanlines = true;
            wrapped[0].mask_only = true;
            wrapped[0].background_palette[1] = 0x123456ff;
            wrapped[0].background_palette[2] = 0xabcdefFF;
            for (unsigned y = 0; y < 8; ++y)
                for (unsigned x = 0; x < 96; ++x)
                    wrapped[0].background_indices.push_back(x < 64 ? 1 : 2);
            assert(overlay.draw(renderer, viewport, 640, 200, fonts_directory, wrapped));
            assert(SDL_RenderPresent(renderer));
            Uint8 r=0,g=0,b=0,a=0;
            assert(SDL_ReadSurfacePixel(surface,639,96,&r,&g,&b,&a));
            assert(r==0x12 && g==0x34 && b==0x56);
            assert(SDL_ReadSurfacePixel(surface,0,97,&r,&g,&b,&a));
            assert(r==0xab && g==0xcd && b==0xef);
            assert(SDL_ReadSurfacePixel(surface,31,104,&r,&g,&b,&a));
            assert(r==0xab && g==0xcd && b==0xef);
            assert(SDL_ReadSurfacePixel(surface,32,104,&r,&g,&b,&a));
            assert(r==0 && g==0 && b==0);
        }
        {
            // Text and its background must follow the same aperture mapping.
            assert(SDL_SetRenderDrawColor(renderer,0,0,0,255));
            assert(SDL_RenderClear(renderer));
            std::array reference{eon::SdlLocalizedTextLabel{
                "Research and development",0,120,96,8,0xffffffff,0x102030ff}};
            auto wrapped = reference;
            wrapped[0].x=576;
            wrapped[0].y=96;
            wrapped[0].linear_scanlines=true;
            assert(overlay.draw(renderer,viewport,640,200,fonts_directory,reference));
            assert(overlay.draw(renderer,viewport,640,200,fonts_directory,wrapped));
            assert(SDL_RenderPresent(renderer));
            unsigned max_difference=0;
            for (int y=0;y<8;++y) for (int x=0;x<96;++x) {
                Uint8 ar,ag,ab,aa,br,bg,bb,ba;
                assert(SDL_ReadSurfacePixel(surface,x,120+y,&ar,&ag,&ab,&aa));
                assert(SDL_ReadSurfacePixel(surface,(576+x)%640,96+y+(576+x)/640,&br,&bg,&bb,&ba));
                max_difference=std::max({max_difference,static_cast<unsigned>(std::abs(int(ar)-int(br))),
                    static_cast<unsigned>(std::abs(int(ag)-int(bg))),
                    static_cast<unsigned>(std::abs(int(ab)-int(bb))),
                    static_cast<unsigned>(std::abs(int(aa)-int(ba)))});
            }
            assert(max_difference == 0);
            const SDL_Rect clip{576,96,32,8};
            assert(SDL_SetRenderClipRect(renderer,&clip));
            assert(overlay.draw(renderer,viewport,640,200,fonts_directory,wrapped));
            SDL_Rect restored{};
            assert(SDL_RenderClipEnabled(renderer) && SDL_GetRenderClipRect(renderer,&restored));
            assert(restored.x==clip.x && restored.y==clip.y && restored.w==clip.w && restored.h==clip.h);
            assert(SDL_SetRenderClipRect(renderer,nullptr));
            assert(SDL_SetRenderDrawColor(renderer,0,0,0,255));
            assert(SDL_RenderClear(renderer));
        }
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        assert(SDL_RenderPresent(renderer));
        Uint8 r=0,g=0,b=0,a=0;
        assert(SDL_ReadSurfacePixel(surface,119,7,&r,&g,&b,&a));
        assert(r==0x11 && g==0x22 && b==0x33 && a==0xff);
        // A changed font directory must invalidate the previous texture.
        // Missing fonts still cover the native cell with its background.
        assert(!overlay.draw(renderer,viewport,640,200,fonts_directory/"missing",labels));
        assert(!overlay.draw(renderer,viewport,640,200,fonts_directory/"missing",labels));
        assert(SDL_RenderPresent(renderer));
        assert(SDL_ReadSurfacePixel(surface,21,3,&r,&g,&b,&a));
        assert(r==0x11 && g==0x22 && b==0x33 && a==0xff);
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        labels[0].text.clear();
        assert(!overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        labels[0].mask_only=true;
        labels[0].width=12;
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory/"missing",labels));
        assert(SDL_RenderPresent(renderer));
        assert(SDL_ReadSurfacePixel(surface,25,3,&r,&g,&b,&a));
        assert(r==0x11 && g==0x22 && b==0x33 && a==0xff);
        assert(SDL_SetRenderDrawColor(renderer, 9, 8, 7, 255));
        const SDL_FRect protected_area{24,0,4,8};
        assert(SDL_RenderFillRect(renderer,&protected_area));
        labels[0].occlusion=eon::SdlNativeTextRect{24,0,4,8};
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        assert(SDL_RenderPresent(renderer));
        assert(SDL_ReadSurfacePixel(surface,25,3,&r,&g,&b,&a));
        assert(r==9 && g==8 && b==7 && a==255);
        assert(SDL_ReadSurfacePixel(surface,22,3,&r,&g,&b,&a));
        assert(r==0x11 && g==0x22 && b==0x33 && a==0xff);
        labels[0].text="Earth";
        labels[0].mask_only=false;
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        assert(SDL_RenderPresent(renderer));
        assert(SDL_ReadSurfacePixel(surface,25,3,&r,&g,&b,&a));
        assert(r==9 && g==8 && b==7 && a==255);
        // A transparent native cell can restore a nonuniform preimage.
        std::array patches{eon::SdlLocalizedTextLabel{"",40,0,4,2,0xffffffff,0,true}};
        patches[0].background_indices = {0, 0, 1, 1, 1, 1, 0, 0};
        patches[0].background_palette[0] = 0x112233ff;
        patches[0].background_palette[1] = 0x445566ff;
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,patches));
        assert(SDL_RenderPresent(renderer));
        assert(SDL_ReadSurfacePixel(surface,40,0,&r,&g,&b,&a));
        assert(r==0x11 && g==0x22 && b==0x33 && a==255);
        assert(SDL_ReadSurfacePixel(surface,43,0,&r,&g,&b,&a));
        assert(r==0x44 && g==0x55 && b==0x66 && a==255);
        // MCGA preimages can use the entire 256-entry palette.
        patches[0].background_indices[0] = 255;
        patches[0].background_palette[255] = 0x778899ff;
        assert(overlay.draw(renderer,viewport,640,200,fonts_directory,patches));
        assert(SDL_RenderPresent(renderer));
        assert(SDL_ReadSurfacePixel(surface,40,0,&r,&g,&b,&a));
        assert(r==0x77 && g==0x88 && b==0x99 && a==255);
        patches[0].background_indices.pop_back();
        assert(!overlay.draw(renderer,viewport,640,200,fonts_directory,patches));
        labels[0].x=639;
        assert(!overlay.draw(renderer,viewport,640,200,fonts_directory,labels));
        overlay.clear();
    }
    assert(SDL_RenderClear(renderer));
    {
        assert(!eon::UnicodeTextRenderer::create(renderer, std::filesystem::path(argv[1]) / "missing"));
        const auto text = eon::UnicodeTextRenderer::create(renderer, std::filesystem::path(argv[1]));
        assert(text);
        assert(text->draw_heading(10, 5, "PROJECT EON"));
        assert(text->draw(10, 55, "PROJECT EON"));
        // Exercise the heading and body fallback fonts with non-Latin text.
        assert(text->draw_heading(10, 90, "\xE6\x97\xA5"));
        assert(text->draw(10, 145, "\xD9\x85"));
        assert(text->draw_wrapped(10, 160, 352, 40, "PROJECT EON"));
        assert(!text->draw_wrapped(10, 160, 0, 40, "PROJECT EON"));
        assert(SDL_RenderPresent(renderer));
        unsigned lit = 0;
        for (int y = 0; y < 50; ++y) {
            for (int x = 0; x < 300; ++x) {
                Uint8 r = 0, g = 0, b = 0, a = 0;
                assert(SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a));
                if (r || g || b) ++lit;
            }
        }
        assert(lit > 100);
    }
    // Measure with the same ordered fallback fonts, size and shaping
    // settings as UnicodeTextRenderer. The translated controls must fit two
    // lines in the 352-pixel inner width used by the launcher.
    assert(TTF_Init());
    auto* engine = TTF_CreateSurfaceTextEngine();
    assert(engine);
    constexpr std::array<const char*, 6> names{{
        "NotoSans-Regular.ttf", "NotoSansArabic-Regular.ttf", "NotoSansDevanagari-Regular.ttf",
        "NotoSansJP-Regular.otf", "NotoSansKR-Regular.otf", "NotoSansSC-Regular.otf"
    }};
    std::array<TTF_Font*, names.size()> fonts{};
    for (std::size_t index = 0; index < names.size(); ++index) {
        fonts[index] = TTF_OpenFont((std::filesystem::path(argv[1]) / names[index]).string().c_str(), 18);
        assert(fonts[index]);
        if (index) assert(TTF_AddFallbackFont(fonts[0], fonts[index]));
    }
    int maximum_height = 0;
    constexpr std::array layout_labels{
        "PRESERVATION PROFILE", "ENHANCED PROFILE", "TUNE MODERN SETTINGS",
        "MODERN GRAPHICS SETTINGS", "ORIGINAL DISPLAY SETTINGS",
        "UP/DOWN: SELECT   LEFT/RIGHT: CHANGE   F10: CLOSE",
        "TOUCH: TAP ROW TO CHANGE   TAP OUTSIDE TO CLOSE",
        "GRAPHICS PRESET", "OUTPUT RESOLUTION", "ASPECT RATIO", "RENDER PACING",
        "PIXEL RECONSTRUCTION", "SMOOTH SCALING", "MODERN FRAME", "MODERN ASSET PACK",
        "DEVELOPER DIAGNOSTICS", "REDUCED MOTION", "SCALE2X (MEMORY ONLY)",
        "SCALE4X (MEMORY ONLY)", "OFF (ORIGINAL PIXELS)", "SETTINGS APPLY TO SDL RENDERING ONLY."
    };
    for (const auto language : eon::supported_launcher_languages()) {
        const auto translator = eon::Translator::from_po_file(
            std::filesystem::path(argv[2]) / (std::string(language) + ".po"));
        // English source text has no separate .po file.
        if (language != "en") assert(!translator.empty());
        for (const auto label : layout_labels) {
            const auto translated = translator.translate(label);
            auto* run = TTF_CreateText(engine, fonts[0], translated.data(), translated.size());
            assert(run);
            if (translated.find_first_of("\xD8\xD9\xDA\xDB") != std::string_view::npos)
                assert(TTF_SetTextDirection(run, TTF_DIRECTION_RTL));
            if (translated.find("\xE0\xA4") != std::string_view::npos
                || translated.find("\xE0\xA5") != std::string_view::npos)
                assert(TTF_SetTextScript(run, TTF_StringToTag("Deva")));
            int width = 0, height = 0;
            assert(TTF_GetTextSize(run, &width, &height));
            const std::string_view key(label);
            const bool subtitle = key == "PRESERVATION PROFILE" || key == "ENHANCED PROFILE"
                || key == "TUNE MODERN SETTINGS";
            if (subtitle) {
                assert(TTF_SetTextWrapWidth(run, 316));
                assert(TTF_GetTextSize(run, &width, &height));
                if (width > 316 || height > 50)
                    std::cerr << language << " " << label << " " << width << "x" << height << '\n';
                assert(width <= 316 && height <= 50);
            } else {
                // F10 uses a 920px panel with 30px padding. Labels and
                // values occupy separate columns of 450px and 410px.
                const bool instruction = key.find("UP/DOWN") == 0 || key.find("TOUCH:") == 0
                    || key.find("SETTINGS APPLY") == 0 || key.find("GRAPHICS SETTINGS") != key.npos
                    || key == "ORIGINAL DISPLAY SETTINGS";
                if (width > (instruction ? 880 : 450))
                    std::cerr << language << " " << label << " " << width << "x" << height << '\n';
                assert(width <= (instruction ? 880 : 450));
            }
            TTF_DestroyText(run);
        }
        for (const auto label : {"CHOOSE ORIGINAL DATA FOLDER (O)", "CHOOSE ORIGINAL ARCHIVE (A)"}) {
            const auto translated = translator.translate(label);
            auto* run = TTF_CreateText(engine, fonts[0], translated.data(), translated.size());
            assert(run);
            if (translated.find_first_of("\xD8\xD9\xDA\xDB") != std::string_view::npos)
                assert(TTF_SetTextDirection(run, TTF_DIRECTION_RTL));
            if (translated.find("\xE0\xA4") != std::string_view::npos
                || translated.find("\xE0\xA5") != std::string_view::npos)
                assert(TTF_SetTextScript(run, TTF_StringToTag("Deva")));
            assert(TTF_SetTextWrapWidth(run, 352));
            int width = 0, height = 0;
            assert(TTF_GetTextSize(run, &width, &height));
            if (height > maximum_height) maximum_height = height;
            if (width > 352 || height > 50)
                std::cerr << language << " " << label << " " << width << "x" << height << '\n';
            assert(width <= 352 && height <= 50);
            TTF_DestroyText(run);
        }
    }
    std::cout << "Maximum wrapped launcher control height: " << maximum_height << "px\n";
    TTF_ClearFallbackFonts(fonts[0]);
    for (auto* font : fonts) TTF_CloseFont(font);
    TTF_DestroySurfaceTextEngine(engine);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}
