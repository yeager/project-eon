#pragma once

#include "engine/deuteros_atari_post_wait_exit.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"

namespace eon {

struct AtariPostWaitReload {
    std::uint64_t generation;
    std::uint32_t source_offset, requested_bytes, stop_before_address;
    std::uint32_t loader_magic;
    std::size_t floppy_reads;
    std::vector<std::uint8_t> intro;
};

// $1e00 is the resident track-2 loader, copied there during boot.
// $1ec4 reads $25fc, $1f06 dispatches to $1f2e, and $2630/$2f06
// establish the loader guard before $1e30 rereads the intro. The final
// sector is rounded up by the source reader. The return is to $b000.
[[nodiscard]] inline std::optional<AtariPostWaitReload> reload_atari_post_wait_intro(
    std::span<const std::uint8_t> disk, const AtariPostWaitExit& exit,
    std::uint32_t screen_25f0, std::uint32_t screen_25f4) {
    if (!exit.generation || exit.selection_word != 1 || exit.stop_before_address != 0x1e00
        || exit.vbl_slot_4 || exit.ikbd_command != 0x80
        || screen_25f0 != 0xb000 || screen_25f4 != 0x71100
        || disk.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return std::nullopt;
    try {
        const DeuterosAtariDisk source(disk);
        const auto loader = source.read_sectors(2, 0, 1, 9);
        if (to_hex(sha256(loader)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7")
            return std::nullopt;
        AtariPostWaitReload result{exit.generation, 0x55800, 0x5e400, 0xb000, 0x850382ea, 0, {}};
        result.intro.reserve(0x5e600);
        std::size_t remaining = result.requested_bytes;
        unsigned track = 0x55800 / 0x1200;
        while (remaining) {
            const unsigned sectors = remaining >= 0x1200 ? 9U
                : static_cast<unsigned>(remaining / 0x200 + 1U);
            const auto part = source.read_sectors(static_cast<std::uint16_t>(track % 80),
                static_cast<std::uint8_t>(track / 80), 1, static_cast<std::uint16_t>(sectors));
            result.intro.insert(result.intro.end(), part.begin(), part.end());
            ++result.floppy_reads;
            ++track;
            remaining -= std::min<std::size_t>(remaining, part.size());
        }
        if (result.floppy_reads != 84 || result.intro.size() != 0x5e600
            || to_hex(sha256(result.intro)) != "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b")
            return std::nullopt;
        return result;
    } catch (const std::runtime_error&) {
        return std::nullopt;
    }
}

} // namespace eon
