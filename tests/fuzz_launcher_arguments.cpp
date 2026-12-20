#include "launcher.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

// Each byte either selects a useful CLI token or starts a short arbitrary
// token. No arguments are opened by the parser. Keep argc and token sizes
// bounded independently of libFuzzer's input limit.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    if (size > 4096) return 0;
    constexpr std::array tokens{
        "--help", "-h", "--data", "--data-dir", "--inspect", "--inspect-json",
        "--inventory", "--game", "millennium", "deuteros", "--platform", "dos",
        "amiga", "atari-st", "--verify-data", "--inspect-save", "--launch-check",
        "--launch-check-json", "--runtime-diagnostics-json", "--native-step-diagnostics-json",
        "--native-startup-input", "--opening-ticks", "--opening-input-held", "--opening-continue",
        "--presentation", "original", "modern", "custom", "--resolution", "1280x720",
        "--aspect", "widescreen", "--language", "-l", "sv", "en", "--release-language",
        "--release-sha256", "--dos-video-profile", "mcga", "--modern-pack", "--modern-packs",
        "--static-control-flow-sidecar", "--reference-trace", "--reference-trace-json",
        "--graphics-preset", "--render-pacing", "--pixel-reconstruction", "--smooth-scaling",
        "--scanlines", "--modern-frame", "--reduced-motion", "0", "1", "2", "off",
    };
    std::vector<std::string> arguments{"project-eon"};
    for (std::size_t offset = 0; offset < size && arguments.size() < 33;) {
        const auto selector = data[offset++];
        if (selector < 224) {
            arguments.emplace_back(tokens[selector % tokens.size()]);
        } else {
            const std::size_t length = offset < size ? data[offset++] % 65 : 0;
            std::string value;
            for (std::size_t i = 0; i < length && offset < size; ++i) {
                // argv strings cannot contain NUL.
                const auto byte = data[offset++];
                value.push_back(byte ? static_cast<char>(byte) : ' ');
            }
            arguments.push_back(std::move(value));
        }
    }
    std::vector<char*> argv;
    for (auto& argument : arguments) argv.push_back(argument.data());
    const auto parse = [&] {
        return eon::parse_command_line(static_cast<int>(argv.size()), argv.data());
    };
    const auto first = parse();
    const auto second = parse();
    if (first.help != second.help || first.error != second.error
        || first.request.has_value() != second.request.has_value()) std::abort();
    if (first.help && (first.request || !first.error.empty())) std::abort();
    if (first.request) {
        if (!first.error.empty() || first.request->language.empty()
            || first.request->data_directory != second.request->data_directory
            || first.request->language != second.request->language) std::abort();
        if (first.request->launch_check && (!first.request->game || !first.request->platform))
            std::abort();
        if (first.request->inspect_json && !first.request->inspect_data) std::abort();
    }
    return 0;
}
