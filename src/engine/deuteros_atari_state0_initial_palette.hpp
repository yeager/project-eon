#pragma once

#include "engine/deuteros_atari_state0_initial_payload.hpp"

#include <array>

namespace eon {

struct DeuterosAtariState0PaletteSetup {
    std::uint64_t generation = 0;
    std::uint16_t object_count = 0;
    std::array<std::uint32_t, 7> object_pointers{};
    std::uint32_t palette_address = 0;
    std::uint32_t optional_address = 0;
    bool optional_flag = false;
    std::uint32_t sprite_address = 0;
    std::uint32_t next_address = 0;
    std::uint32_t last_address = 0;
    std::uint16_t last_word = 0;
    std::array<std::uint16_t, 16> palette{};
    std::uint32_t stop_before_address = 0;
};

// $151ae relocates the source header and requests XBIOS 6 at
// $15236. Project the palette and addresses from the actual read
// buffer. The caller owns applying the palette to its virtual display.
[[nodiscard]] inline std::optional<DeuterosAtariState0PaletteSetup>
project_deuteros_atari_state0_palette(
    const DeuterosAtariState0InitialPayload& payload) {
    const char* hash = nullptr;
    if (payload.logical_offset == 0x16800 && payload.requested_bytes == 0x1faee
        && payload.payload_read.size() == 0x1fc00)
        hash = "9b3f0f7df943d89b909cf65216fa12a7753d7db0f88b8eb4634d27fcd5fcdbc9";
    else if (payload.logical_offset == 0x3de00 && payload.requested_bytes == 0xde10
        && payload.payload_read.size() == 0xe000)
        hash = "519a348b5aa239bb8a73c6973cf922449bc3faa3bd61bb0bedb3cc8772224717";
    if (!payload.generation || !hash || to_hex(sha256(payload.payload_read)) != hash)
        return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> std::uint16_t {
        return static_cast<std::uint16_t>((bytes[i] << 8U) | bytes[i + 1]);
    };
    const auto longword = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(word(i)) << 16U) | word(i + 2);
    };
    const auto relocate = [&](std::uint32_t offset) -> std::optional<std::uint32_t> {
        if (!offset) return 0;
        if (offset >= payload.requested_bytes) return std::nullopt;
        return 0x273a2U + offset;
    };
    DeuterosAtariState0PaletteSetup result;
    result.generation = payload.generation;
    result.object_count = word(4);
    for (std::size_t i = 0; i < result.object_pointers.size(); ++i) {
        const auto address = relocate(longword(6 + i * 4));
        if (!address) return std::nullopt;
        result.object_pointers[i] = *address;
    }
    const auto palette_offset = longword(34);
    if (palette_offset > payload.requested_bytes || payload.requested_bytes - palette_offset < 32)
        return std::nullopt;
    result.palette_address = 0x273a2U + palette_offset;
    for (std::size_t i = 0; i < result.palette.size(); ++i) {
        result.palette[i] = word(palette_offset + i * 2);
        if (result.palette[i] & 0xf888U) return std::nullopt;
    }
    const auto optional = relocate(longword(38));
    const auto sprite = relocate(longword(46));
    const auto next = relocate(longword(50));
    const auto last = relocate(longword(54));
    if (!optional || !sprite || !next || !last) return std::nullopt;
    result.optional_address = *optional;
    result.optional_flag = longword(42) != 0;
    result.sprite_address = *sprite;
    // Unlike the optional pointers, these two fields always add the
    // payload base, including when their stored offset is zero.
    result.next_address = *next ? *next : 0x273a2U;
    result.last_address = *last ? *last : 0x273a2U;
    result.last_word = word(58);
    result.stop_before_address = 0x15236;
    return result;
}

} // namespace eon
