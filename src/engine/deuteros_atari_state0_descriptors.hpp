#pragma once

#include "engine/deuteros_atari_state0_script.hpp"
#include "engine/deuteros_atari_state0_initial_palette.hpp"

namespace eon {

// $1744a and its $174ee subroutine write the intermediate descriptor
// workspace, including the auxiliary area at $172ca. Only bounded,
// nonnegative descriptor headers are admitted here.
[[nodiscard]] inline bool project_deuteros_atari_state0_descriptors(
    const DeuterosAtariState0InitialPayload& payload, unsigned index,
    const std::span<std::uint8_t> workspace) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800 || setup->sprite_address != 0x273a2 + 0xbd6
        || index > 18 || workspace.size() != 0x466) return false;
    constexpr std::size_t base = 0xbd6, destination_base = 0x16ee4;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto lng = [&](std::size_t i) -> std::uint32_t {
        return (static_cast<std::uint32_t>(word(i)) << 16U) | word(i + 2);
    };
    const auto desc = base + index * 0x1c;
    if (desc + 0x1c > payload.requested_bytes) return false;
    const auto header = word(desc);
    if (header >= 0x8000 || (header && (header > 31 || base < 0x80))) return false;
    std::array<std::uint8_t, 0x466> next{};
    std::copy(workspace.begin(), workspace.end(), next.begin());
    const auto put = [&](std::size_t i, unsigned v) {
        next[i] = static_cast<std::uint8_t>(v >> 8U); next[i + 1] = static_cast<std::uint8_t>(v);
    };
    const auto ptr = [&](std::size_t i, std::uint32_t v) {
        put(i, v >> 16U); put(i + 2, v);
    };
    const auto copy_words = [&](std::size_t source, std::size_t dest, std::size_t capacity) {
        if (source > payload.requested_bytes - 2) return false;
        const auto count = static_cast<std::size_t>(static_cast<std::uint16_t>(word(source) << 3U)) + 1;
        if (count > capacity || count * 2 > payload.requested_bytes - source - 2
            || dest + count * 2 > next.size()) return false;
        for (std::size_t n = 0; n < count; ++n) put(dest + n * 2, word(source + 2 + n * 2));
        return true;
    };
    if (!header) ptr(0x16f06 - destination_base, 0);
    else {
        const auto offset = lng(base - 0x80 + header * 4);
        if (!offset) ptr(0x16f06 - destination_base, 0);
        else {
            if (offset > payload.requested_bytes - base - 2
                || !copy_words(base + offset, 0x172ca - destination_base, 64)) return false;
            ptr(0x16f06 - destination_base, 0x172ca);
        }
    }
    for (unsigned n = 0; n < 6; ++n) {
        const auto offset = lng(desc + 4 + n * 4);
        if (offset & 1U) continue;
        const auto p = 0x16eee - destination_base + n * 4;
        if (!offset) { ptr(p, 0); continue; }
        if (offset > payload.requested_bytes - base - 2) return false;
        const auto dest = 0x16f0a + n * 0xa0;
        if (!copy_words(base + offset, dest - destination_base, 80)) return false;
        ptr(p, dest);
    }
    put(0, word(desc + 2));
    std::copy(next.begin(), next.end(), workspace.begin());
    return true;
}

} // namespace eon
