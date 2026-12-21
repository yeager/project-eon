#pragma once

#include "engine/deuteros_atari_state0_initial_dispatch.hpp"

#include <array>

namespace eon {

struct DeuterosAtariState0SpriteProjection {
    std::uint64_t generation = 0;
    std::uint16_t saved_d7 = 0;
    std::size_t copied_descriptors = 0;
    std::uint32_t stop_before_address = 0;
};

// $17706 selects descriptor zero in $1744a. This routine builds
// intermediate sprite descriptors. It does not write the framebuffer.
// The workspace corresponds to virtual addresses [$16ee4,$1723c).
[[nodiscard]] inline std::optional<DeuterosAtariState0SpriteProjection>
advance_deuteros_atari_state0_initial_sprites(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialDispatch& dispatch,
    const std::span<std::uint8_t> workspace) {
    constexpr std::uint32_t base = 0x16ee4;
    if (!dispatch.generation || dispatch.stop_before_address != 0x138ea
        || workspace.size() != 0x358 || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x424a, 0xa4))) !=
            "53449811e0019041f649ad95a046ec37e61627ee265ec279772143b531364c21"
        || to_hex(sha256(loaded.subspan(0x4506, 8))) !=
            "51192e85071e7aecf64076fa5ef544a0fdc41c8bf18069d8c8b0fec345eb7046")
        return std::nullopt;
    const auto word = [&](std::uint32_t address) -> std::uint16_t {
        const auto i = static_cast<std::size_t>(address - 0x13200);
        return static_cast<std::uint16_t>((loaded[i] << 8U) | loaded[i + 1]);
    };
    const auto longword = [&](std::uint32_t address) -> std::uint32_t {
        return (static_cast<std::uint32_t>(word(address)) << 16U) | word(address + 2);
    };
    // The source's initial $1740a pointer selects $1740e. Its first
    // word is zero, so $174ee clears the seventh pointer.
    if (longword(0x1740a) != 0x1740e || word(0x1740e) != 0)
        return std::nullopt;
    std::array<std::uint8_t, 0x358> next{};
    std::copy(workspace.begin(), workspace.end(), next.begin());
    const auto put_word = [&](std::uint32_t address, std::uint16_t value) {
        const auto i = static_cast<std::size_t>(address - base);
        next[i] = static_cast<std::uint8_t>(value >> 8U);
        next[i + 1] = static_cast<std::uint8_t>(value);
    };
    const auto put_long = [&](std::uint32_t address, std::uint32_t value) {
        put_word(address, static_cast<std::uint16_t>(value >> 16U));
        put_word(address + 2, static_cast<std::uint16_t>(value));
    };
    put_long(0x16f06, 0);
    std::size_t copied = 0;
    for (std::uint32_t n = 0; n < 6; ++n) {
        const auto offset = longword(0x17412 + n * 4);
        if (offset & 1U) continue;
        if (!offset) {
            put_long(0x16eee + n * 4, 0);
            continue;
        }
        if (offset > 0x17a00 - 0x1740e - 2) return std::nullopt;
        const auto source = 0x1740e + offset;
        const auto count = static_cast<std::uint32_t>(
            static_cast<std::uint16_t>(word(source) << 3U)) + 1U;
        const auto destination = 0x16f0a + n * 0xa0;
        if (count > 0xa0 / 2 || count > (0x17a00 - source - 2) / 2
            || destination + count * 2 > base + next.size()) return std::nullopt;
        for (std::uint32_t i = 0; i < count; ++i)
            put_word(destination + i * 2, word(source + 2 + i * 2));
        put_long(0x16eee + n * 4, destination);
        ++copied;
    }
    const auto saved_d7 = word(0x17410);
    put_word(0x16ee4, saved_d7);
    std::copy(next.begin(), next.end(), workspace.begin());
    return DeuterosAtariState0SpriteProjection{dispatch.generation, saved_d7, copied, 0x138f0};
}

} // namespace eon
