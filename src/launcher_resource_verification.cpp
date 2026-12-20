#include "launcher_resource_verification.hpp"

#include "i18n.hpp"
#include "platform/resource_paths.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <array>
#include <ostream>
#include <string_view>

namespace eon {
namespace {

// Ignore the final cwd-relative candidate in the normal launcher lookup.
// In particular, never let a developer checkout hide an incomplete install.
template <std::size_t N>
std::filesystem::path installed_file(const std::filesystem::path& executable_base,
    const std::array<std::filesystem::path, N>& candidates,
    const std::filesystem::path& suffix = {}) {
    for (const auto& candidate : candidates) {
        if (candidate.empty() || !candidate.is_absolute()) continue;
        const auto file = suffix.empty() ? candidate : candidate / suffix;
        if (is_installed_launcher_file(executable_base, file)) return file;
    }
    return {};
}

} // namespace

int verify_launcher_resources(const std::filesystem::path& executable_base, std::ostream& out,
    std::ostream& errors) {
    if (!executable_base.is_absolute()) {
        errors << "Launcher verification requires an absolute executable base path.\n";
        return 1;
    }
    constexpr std::array<std::string_view, 8> cards{{
        "millennium.png", "deuteros.png", "dos-platform-v1.png", "amiga-platform-v1.png",
        "atari-st-platform-v1.png", "original-profile-v1.png", "modern-profile-v1.png",
        "custom-profile-v1.png",
    }};
    const auto decode_image = [&](const std::string_view category, const std::string_view name) {
        const auto file = installed_file(executable_base, launcher_asset_paths(executable_base, category, name));
        if (file.empty()) {
            errors << "Missing installed launcher image: " << category << '/' << name << '\n';
            return false;
        }
        const auto filename = sdl_resource_filename(file);
        SDL_Surface* image = IMG_Load(filename.c_str());
        const bool valid = image && image->w > 0 && image->h > 0;
        if (!valid) errors << "Unable to decode launcher image: " << file << ": " << SDL_GetError() << '\n';
        if (image) SDL_DestroySurface(image);
        return valid;
    };
    for (const auto card : cards) if (!decode_image("cards", card)) return 1;
    if (!decode_image("branding", "project-eon-logo-v2.png")) return 1;

    constexpr std::array<std::string_view, 6> fonts{{
        "NotoSans-Regular.ttf", "NotoSansArabic-Regular.ttf", "NotoSansDevanagari-Regular.ttf",
        "NotoSansJP-Regular.otf", "NotoSansKR-Regular.otf", "NotoSansSC-Regular.otf",
    }};
    const auto font_roots = launcher_font_paths(executable_base);
    // Match the launcher’s single-directory font bundle contract.
    const auto first_font = installed_file(executable_base, font_roots, fonts.front());
    if (first_font.empty()) {
        errors << "Missing installed launcher font: " << fonts.front() << '\n';
        return 1;
    }
    if (!TTF_Init()) {
        errors << "Unable to initialize SDL_ttf: " << SDL_GetError() << '\n';
        return 1;
    }
    for (const auto name : fonts) {
        const auto file = first_font.parent_path() / name;
        if (!is_installed_launcher_file(executable_base, file)) {
            errors << "Missing or external installed launcher font: " << name << '\n';
            TTF_Quit();
            return 1;
        }
        const auto filename = sdl_resource_filename(file);
        TTF_Font* font = TTF_OpenFont(filename.c_str(), 18.0F);
        if (!font) {
            errors << "Unable to open launcher font: " << file << ": " << SDL_GetError() << '\n';
            TTF_Quit();
            return 1;
        }
        TTF_CloseFont(font);
    }
    TTF_Quit();

    for (const auto language : supported_launcher_languages()) {
        if (language == "en") continue;
        const auto file = installed_file(executable_base, launcher_locale_paths(executable_base),
            std::string(language) + ".po");
        if (file.empty() || Translator::from_po_file(file).empty()) {
            errors << "Missing or empty installed launcher catalog: " << language << '\n';
            return 1;
        }
    }
    out << "Launcher resources verified: 9 images, 6 fonts, and "
        << supported_launcher_languages().size() - 1 << " catalogs.\n";
    return 0;
}

} // namespace eon
