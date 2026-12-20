#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <string_view>

namespace eon {

// SDL paths are UTF-8 on every platform, including Windows.
[[nodiscard]] inline std::filesystem::path sdl_resource_path(const char* utf8) {
    if (!utf8) return {};
    const std::string_view bytes(utf8);
    return std::filesystem::path(std::u8string(bytes.begin(), bytes.end()));
}

[[nodiscard]] inline std::string sdl_resource_filename(const std::filesystem::path& path) {
    const auto utf8 = path.u8string();
    return {utf8.begin(), utf8.end()};
}

// Installed resources may be symlinked inside the installation prefix, but
// must not resolve outside it. Reject missing or inaccessible files as well.
[[nodiscard]] bool is_installed_launcher_file(const std::filesystem::path& executable_base,
    const std::filesystem::path& file);

// Candidate locations used by relocated desktop packages. SDL_GetBasePath()
// returns Contents/Resources by default for macOS/iOS bundles, while the
// desktop macOS packager stores renderer assets beside the executable in
// Contents/MacOS/assets. A developer build may additionally opt into
// source-tree fallbacks, but installed packages must resolve their own
// resources without a checkout present.
[[nodiscard]] std::array<std::filesystem::path, 6> launcher_asset_paths(
    const std::filesystem::path& executable_path,
    const std::filesystem::path& category,
    const std::filesystem::path& filename,
    const std::filesystem::path& source_root = {});

[[nodiscard]] std::array<std::filesystem::path, 6> launcher_font_paths(
    const std::filesystem::path& executable_path,
    const std::filesystem::path& source_root = {});

[[nodiscard]] std::array<std::filesystem::path, 4> launcher_locale_paths(
    const std::filesystem::path& executable_path);

} // namespace eon
