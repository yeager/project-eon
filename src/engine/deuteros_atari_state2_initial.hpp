#pragma once

#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/sha256.hpp"
#include <algorithm>
#include <array>

namespace eon {

// The first disk remains a separate input. No media is substituted or written.

struct AtariState2DiskLoad {
    std::uint64_t generation;
    std::uint32_t boot_signature, requested_bytes;
    std::vector<std::uint8_t> game, header_read, payload;
};

// Isolated projection with selector 2 supplied explicitly. The intro-to-selector
// call path has not been established.
[[nodiscard]] inline std::optional<AtariState2DiskLoad> read_atari_state2_disk(
    std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> disk2,
    std::uint64_t generation, unsigned selector) {
    if (!generation || selector != 2
        || disk1.size() != DeuterosAtariDisk::standard_size
        || disk2.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
        || to_hex(sha256(disk2)) != "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
        return std::nullopt;
    const auto boot = read_deuteros_atari_physical_raw_range(disk2, 0, 0x400);
    auto game = read_deuteros_atari_physical_raw_range(disk2, 0x4800, 0x4800);
    auto header = read_deuteros_atari_physical_raw_range(disk2, 0x2d000, 0x400);
    if (!boot || !game || !header
        || to_hex(sha256(*boot)) != "c5cbaa10d4fadf8c101e45720a131df1e65655287d3bd8093057b9d7e2440b52"
        || to_hex(sha256(*game)) != "78b1755e6bdd25de58c969a1a471d6247f55181565ef111d496bb8bb1bf9714c"
        || to_hex(sha256(*header)) != "f5e605d327511cd58ff76c1fa0887185ec7f2e9dd3c14764ee0cee21d1491b59")
        return std::nullopt;
    const auto longword = [](std::span<const std::uint8_t> b, std::size_t p) {
        return (static_cast<std::uint32_t>(b[p]) << 24U)
            | (static_cast<std::uint32_t>(b[p+1]) << 16U)
            | (static_cast<std::uint32_t>(b[p+2]) << 8U) | b[p+3];
    };
    const auto signature = longword(*boot, 0x3fc);
    const auto offset = longword(*game, 0x5b8);
    const auto length = longword(*header, 0);
    if (signature != 0x8b632804 || offset != 0x2d000 || length != 0x13b36)
        return std::nullopt;
    // $13a60 requests the length in the header. The raw reader rounds
    // the final partial track to the next sector.
    auto payload = read_deuteros_atari_physical_raw_range(disk2, offset, 0x13c00);
    if (!payload || to_hex(sha256(*payload)) !=
        "be90cd1e7375eea9791b175250ee3130063d954028eb880f29306b2af9e8a65f")
        return std::nullopt;
    return AtariState2DiskLoad{generation, signature, length,
        std::move(*game), std::move(*header), std::move(*payload)};
}

struct AtariState2FirstFrame {
    std::uint64_t generation;
    std::uint32_t palette_address, sound_address, stop_before_address;
    std::uint16_t sound_number;
    std::array<std::uint16_t, 16> palette;
    std::array<std::uint8_t, 5 * 0x18> slots;
    std::array<std::uint8_t, 32000> screen;
    // Services still have to be applied before publishing the frame.
    std::array<std::uint32_t, 3> required_services;
};

// The five initial slots all contain $ff and type 3 with timer 1.
// $1529a decrements the timers; $15354 skips all five sprites.
// The source requests palette, sound initialization and VBL installation
// before reaching $155c4. Their effects belong to separate services.
[[nodiscard]] inline std::optional<AtariState2FirstFrame> project_atari_state2_first_frame(
    const AtariState2DiskLoad& load) {
    if (!load.generation || load.boot_signature != 0x8b632804
        || load.requested_bytes != 0x13b36 || load.game.size() != 0x4800
        || load.payload.size() != 0x13c00 || load.header_read.size() != 0x400
        || to_hex(sha256(load.game)) != "78b1755e6bdd25de58c969a1a471d6247f55181565ef111d496bb8bb1bf9714c"
        || to_hex(sha256(load.header_read)) != "f5e605d327511cd58ff76c1fa0887185ec7f2e9dd3c14764ee0cee21d1491b59"
        || to_hex(sha256(load.payload)) != "be90cd1e7375eea9791b175250ee3130063d954028eb880f29306b2af9e8a65f")
        return std::nullopt;
    const auto word = [&](std::size_t p) {
        return static_cast<std::uint16_t>((load.payload[p] << 8U) | load.payload[p+1]);
    };
    const auto longword = [&](std::size_t p) {
        return (static_cast<std::uint32_t>(word(p)) << 16U) | word(p+2);
    };
    if (word(4) != 5 || longword(34) != 0xa8c || longword(38) != 0x176c
        || word(0x176c) != 2)
        return std::nullopt;
    AtariState2FirstFrame result{load.generation, 0x273a2 + 0xa8c, 0x273a2 + 0x176c,
        0x155c4, 2, {}, {}, {}, {0x15236, 0x155d6, 0x14afe}};
    std::copy_n(load.game.begin() + 0x1e30, result.slots.size(), result.slots.begin());
    for (std::size_t i = 0; i < 5; ++i) {
        const auto offset = longword(6 + 4*i);
        if (offset > load.requested_bytes - 10 || word(offset) != 0xff
            || word(offset+6) != 3 || word(offset+8) != 1) return std::nullopt;
        const auto slot = i * 0x18;
        std::copy_n(load.payload.begin() + offset, 10, result.slots.begin() + slot);
        const auto script = 0x273a2U + offset + 10U;
        for (unsigned j = 0; j < 4; ++j)
            result.slots[slot+0x10+j] = static_cast<std::uint8_t>(script >> (24U - 8U*j));
        result.slots[slot+9] = 0;
    }
    for (std::size_t i = 0; i < result.palette.size(); ++i) {
        result.palette[i] = word(0xa8c + i*2);
        if (result.palette[i] & 0xf888U) return std::nullopt;
    }
    if (to_hex(sha256(result.slots)) != "29e9c2eae6f9ce9d314aed86323173a1ed67f731cd120495b985a0bb7db68fd4")
        return std::nullopt;
    return result;
}

} // namespace eon
