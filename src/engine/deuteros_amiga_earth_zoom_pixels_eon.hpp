#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace eon::deuteros_amiga_earth_zoom_detail {

// Project the map transfers at $2f88e. $2f94e is a separate routine,
// outside this caller's tail jump at $2f93c.
[[nodiscard]] inline bool reconstruct(std::span<std::uint8_t> scratch,
    std::span<std::uint8_t> display,
    const std::array<std::span<const std::uint8_t>, 3>& sprites,
    const bool forward = false) {
    if (scratch.size() != 0x7d00 || display.size() != 0x7d00) return false;
    constexpr std::size_t base = 0x256c0;
    const auto at = [](std::size_t address) { return address - base; };
    const auto get = [&](std::size_t address) {
        const auto i = at(address);
        return (std::uint32_t{scratch[i]} << 24) | (std::uint32_t{scratch[i + 1]} << 16)
            | (std::uint32_t{scratch[i + 2]} << 8) | scratch[i + 3];
    };
    const auto put = [&](std::size_t address, std::uint32_t value) {
        const auto i = at(address);
        for (unsigned n = 0; n < 4; ++n)
            scratch[i + n] = static_cast<std::uint8_t>(value >> (24U - 8U * n));
    };
    const auto copy = [&](std::size_t destination, std::size_t source, std::size_t size) {
        // The source uses forward longword copies. Preserve their order.
        for (std::size_t i = 0; i < size; i += 4) put(destination + i, get(source + i));
    };
    const auto draw = [&](std::span<const std::uint8_t> source, std::size_t destination,
                          unsigned width, unsigned height, unsigned stride, unsigned plane_stride) {
        if (source.size() < 4 || ((unsigned(source[0]) << 8U) | source[1]) != width
            || ((unsigned(source[2]) << 8U) | source[3]) != (0x8000U | height)
            || width % 4U || width / 4U * 2U > stride) return false;
        std::size_t cursor = 4;
        unsigned word = 0;
        const unsigned total = width / 4U * height * 4U;
        const auto emit = [&](std::uint8_t first, std::uint8_t second) {
            const auto group = word % (width / 4U);
            const auto row = (word / (width / 4U)) % height;
            const auto plane = word / (width / 4U * height);
            const auto address = destination + plane * plane_stride + row * stride + group * 2U;
            if (address < base || address + 2U > base + scratch.size()) return false;
            scratch[at(address)] = first; scratch[at(address) + 1U] = second;
            ++word;
            return true;
        };
        while (word < total) {
            if (cursor >= source.size()) return false;
            const auto control = source[cursor++];
            const auto family = control >> 6U;
            unsigned count = control & 63U;
            if (!family) {
                count = control ? control : 256U;
                while (count-- && word < total) {
                    if (cursor + 2U > source.size() || !emit(source[cursor], source[cursor + 1U])) return false;
                    cursor += 2U;
                }
            } else {
                if (family == 2) {
                    if (cursor >= source.size()) return false;
                    count = (count << 8U) | source[cursor++];
                }
                if (!count) count = 65536U;
                std::uint8_t first, second;
                if (family == 1) {
                    if (cursor >= source.size()) return false;
                    first = second = source[cursor++];
                } else {
                    if (cursor + 2U > source.size()) return false;
                    second = source[cursor]; first = source[cursor + 1U];
                    if (word + count < total) cursor += 2U;
                }
                while (count-- && word < total) if (!emit(first, second)) return false;
            }
        }
        return true;
    };
    // $2f6f0 draws $49 into $28bc0, then crops its four planes.
    if (!draw(sprites[0], 0x28bc0, 56, 116, 28, 0xd20)) return false;
    for (std::size_t plane = 0; plane < 4; ++plane)
        for (std::size_t row = 0; row < 106; ++row)
            copy(0x27140 + plane * 0x6a0 + row * 16,
                0x28bc0 + 0x194 + plane * 0xd20 + row * 28, 16);
    // $2f6aa clears the four small planes and draws $0a and $03.
    std::fill_n(scratch.begin(), 0x1a80, std::uint8_t{0});
    if (!draw(sprites[1], 0x25740, 32, 54, 16, 0x6a0)
        || !draw(sprites[2], 0x25aa0, 24, 40, 16, 0x6a0)) return false;
    // $2f8b6 restores the cropped image before the zoom passes.
    if (!forward) copy(0x28bc0, 0x27140, 0x1a80);
    // $2e1ae reads the live mask at a fixed origin for each of the
    // 51 passes. A0 and A2 move back 32 bytes between passes.
    for (unsigned pass = 0; pass < (forward ? 53U : 51U); ++pass) {
        const unsigned step = forward ? 1U + 2U * pass : 100U - 2U * pass;
        const unsigned offset = step * 16U;
        const unsigned longs = 0x1a8U - 4U * step;
        for (unsigned word = 0; word < longs; ++word) {
            const auto pos = word * 4U;
            std::uint32_t mask = 0;
            for (unsigned plane = 0; plane < 4; ++plane)
                mask |= get(0x256c0U + plane * 0x6a0U + pos);
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto p = plane * 0x6a0U + pos;
                const auto old = get(0x256c0U + p);
                const auto incoming = get(0x27140U + offset + p);
                put(0x28bc0U + offset + p, (incoming | mask) & (old | ~mask));
            }
        }
    }
    // Only the final $2f79c transfer matters to the resulting display.
    for (std::size_t plane = 0; plane < 4; ++plane)
        for (std::size_t row = 0; row < 102; ++row)
            std::copy_n(scratch.begin() + static_cast<std::ptrdiff_t>(at(0x28bc0 + plane * 0x6a0 + row * 16)),
                16, display.begin() + static_cast<std::ptrdiff_t>(plane * 0x1f40 + 0xa66 + row * 40));
    return true;
}

} // namespace eon::deuteros_amiga_earth_zoom_detail
