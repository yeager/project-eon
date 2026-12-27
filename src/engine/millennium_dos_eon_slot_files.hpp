#pragma once

#include "data/millennium_dos_game_data.hpp"
#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace eon {

// Eon-owned containers. Only bytes produced by the checked DOS writer enter
// this interface. Original media paths are never used for file I/O.
class MillenniumDosEonSlotFiles {
public:
    explicit MillenniumDosEonSlotFiles(std::filesystem::path directory)
        : directory_(std::move(directory)) {}

    [[nodiscard]] bool contains(unsigned slot) const {
        if (slot < 1 || slot > 4 || directory_.empty()) return false;
        std::error_code ec;
        const auto status = std::filesystem::symlink_status(filename(slot), ec);
        return ec ? ec != std::errc::no_such_file_or_directory : std::filesystem::exists(status);
    }

    [[nodiscard]] std::optional<std::vector<std::uint8_t>> read(unsigned slot) const {
        if (slot < 1 || slot > 4 || directory_.empty()) return std::nullopt;
        const auto path = filename(slot);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path, ec)) || ec
            || std::filesystem::file_size(path, ec) != header_size + MillenniumDosSaveLayout::serialized_size || ec)
            return std::nullopt;
        std::ifstream input(path, std::ios::binary);
        std::array<std::uint8_t, header_size> header{};
        std::vector<std::uint8_t> bytes(MillenniumDosSaveLayout::serialized_size);
        if (!input.read(reinterpret_cast<char*>(header.data()), header.size())
            || !input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))
            || !std::equal(magic.begin(), magic.end(), header.begin())
            || header[magic.size()] != slot || !valid_payload(bytes)) return std::nullopt;
        const auto digest = sha256(bytes);
        if (!std::equal(digest.begin(), digest.end(), header.begin() + magic.size() + 1U))
            return std::nullopt;
        return bytes;
    }

    [[nodiscard]] bool write(unsigned slot, std::span<const std::uint8_t> bytes) const {
        if (slot < 1 || slot > 4 || directory_.empty()
            || !valid_payload(bytes)) return false;
        std::error_code ec;
        std::filesystem::create_directories(directory_, ec);
        if (ec || !std::filesystem::is_directory(std::filesystem::symlink_status(directory_, ec)) || ec)
            return false;
        const auto path = filename(slot);
        const auto status = std::filesystem::symlink_status(path, ec);
        if (ec && ec != std::errc::no_such_file_or_directory) return false;
        if (std::filesystem::exists(status) && !read(slot)) return false;

        // An exclusively created directory keeps the staging file on the same
        // filesystem and avoids overwriting an unrelated temporary file.
        std::filesystem::path staging;
        for (unsigned attempt = 0; attempt < 100; ++attempt) {
            staging = directory_ / (".slot-" + std::to_string(slot) + "-stage-" + std::to_string(attempt));
            ec.clear();
            if (std::filesystem::create_directory(staging, ec)) break;
            staging.clear();
            if (ec && ec != std::errc::file_exists) return false;
        }
        if (staging.empty()) return false;
        const auto temporary = staging / "container";
        const auto cleanup = [&] {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            std::filesystem::remove(staging, ignored);
        };
        std::array<std::uint8_t, header_size> header{};
        std::copy(magic.begin(), magic.end(), header.begin());
        header[magic.size()] = static_cast<std::uint8_t>(slot);
        const auto digest = sha256(bytes);
        std::copy(digest.begin(), digest.end(), header.begin() + magic.size() + 1U);
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char*>(header.data()), header.size());
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        output.close();
        if (!output) { cleanup(); return false; }
        std::filesystem::rename(temporary, path, ec);
        cleanup();
        return !ec;
    }

private:
    [[nodiscard]] static bool valid_payload(std::span<const std::uint8_t> bytes) {
        return bytes.size() == MillenniumDosSaveLayout::serialized_size
            && bytes[0] == 0x56 && bytes[1] == 0;
    }
    static constexpr std::array<std::uint8_t, 8> magic{'E','O','N','M','2','2','S','1'};
    static constexpr std::size_t header_size = magic.size() + 1U + Sha256Digest{}.size();
    [[nodiscard]] std::filesystem::path filename(unsigned slot) const {
        return directory_ / ("slot-" + std::to_string(slot) + ".eon-save");
    }
    std::filesystem::path directory_;
};

} // namespace eon
