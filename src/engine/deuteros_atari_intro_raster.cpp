#include "engine/deuteros_atari_intro_raster.hpp"
#include "engine/deuteros_atari_intro_text.hpp"

#include "data/sha256.hpp"

namespace eon {
namespace {

constexpr std::size_t records_offset = 0x48006;
constexpr std::size_t records_end = 0x48442;
constexpr std::size_t raster_offset = 0x48442;
constexpr std::size_t font_offset = 0x48550;
constexpr std::size_t font_size = 96 * 12;

std::uint16_t word_at(const std::span<const std::uint8_t> bytes, const std::size_t offset) {
    return static_cast<std::uint16_t>((bytes[offset] << 8) | bytes[offset + 1]);
}

bool matches(const std::span<const std::uint8_t> bytes, const std::size_t offset,
    const std::size_t size, const char* hash) {
    return offset <= bytes.size() && size <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, size))) == hash;
}

} // namespace

std::optional<DeuterosAtariIntroRaster> raster_deuteros_atari_intro(
    const std::span<const std::uint8_t> bytes, const DeuterosAtariRawRangeLoadPlan& state1,
    const std::span<const std::uint8_t> initial_screen, const bool localized_overlay) {
    if (state1.source_offset != 0x55800 || state1.destination != 0xb000
        || state1.byte_count != 0x5e400 || bytes.size() != state1.byte_count
        || initial_screen.size() != 32000
        || !matches(bytes, records_offset, records_end - records_offset,
            "033a23650e837dabbd4d55a851b7ce1c7ca7eda22cb78c5ef2e55949cbd736dc")
        || !matches(bytes, raster_offset, 0x10a,
            "263c87cccbbd675ae19bc10261684cada055e3fbcad5d7644475f4b616789394")
        || !matches(bytes, font_offset, font_size,
            "7084697b2b6ade28845b9c5b12415d91f28dae593de73fdf56a0c0a6f9eeef05")
        || (localized_overlay && !verify_deuteros_atari_intro_text(bytes))) {
        return std::nullopt;
    }

    DeuterosAtariIntroRaster result{{initial_screen.begin(), initial_screen.end()}, 0, 0};
    std::size_t cursor = records_offset;
    // The following record points into code. Its drawing destination is not
    // established, so the verified record window is the explicit boundary.
    while (cursor < records_end) {
        if (records_end - cursor < 4) return std::nullopt;
        const auto y = word_at(bytes, cursor);
        unsigned x = word_at(bytes, cursor + 2);
        cursor += 4;
        if (y > 191 || x >= 320) return std::nullopt;
        while (cursor < records_end && bytes[cursor] >= 0x20) {
            const bool suppress = localized_overlay && deuteros_atari_intro_text_suppressed(cursor);
            const auto character = bytes[cursor++];
            if (character >= 0x80) return std::nullopt;
            const auto glyph = font_offset + (character - 0x20) * 12;
            for (unsigned column = 0; column < 6; ++column) {
                const auto bits = word_at(bytes, glyph + column * 2);
                if (bits == 0xffff) break;
                if (x >= 320) return std::nullopt;
                for (unsigned row = 0; row < 9; ++row) {
                    if (suppress || !(bits & (1U << (8 - row)))) continue;
                    const auto byte = (y + row) * 160 + (x / 16) * 8 + (x % 16) / 8;
                    const auto mask = static_cast<std::uint8_t>(1U << (7 - x % 8));
                    for (unsigned plane = 0; plane < 4; ++plane)
                        result.screen[byte + plane * 2] |= mask;
                }
                ++x;
            }
        }
        if (cursor >= records_end) return std::nullopt;
        ++cursor;
        cursor = (cursor + 1) & ~std::size_t{1};
        if (cursor > records_end) return std::nullopt;
        ++result.records;
    }
    if (result.records != 18) return std::nullopt;
    result.next_relative_offset = cursor;
    return result;
}

} // namespace eon
