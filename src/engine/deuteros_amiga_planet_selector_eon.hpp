#pragma once

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// $3161c resolves the byte supplied by the ship/planet UI to the star
// index consumed by $20e18. This is a read-only projection of the local
// branch. The caller must own the source table at $1c3b8 and the input.
struct DeuterosAmigaPlanetSelectorEon {
    std::uint16_t star_index = 0;
    bool changed = false;
};

// $20e18 installs the per-star pointers and loads the first ship index
// from the word table at $19646. The title image contains ten words.
struct DeuterosAmigaStarContextEon {
    std::uint16_t star_index = 0, first_ship = 0;
    std::uint32_t upper_mask = 0, lower_mask = 0, star_state = 0;
};

[[nodiscard]] constexpr std::optional<DeuterosAmigaStarContextEon>
resolve_deuteros_amiga_star_context(std::uint16_t index,
    std::span<const std::uint8_t> first_ship_words) noexcept {
    if (first_ship_words.size() != 20 || index >= 10) return std::nullopt;
    const auto offset = static_cast<std::size_t>(index) * 2U;
    const auto first_ship = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(first_ship_words[offset]) << 8U)
        | first_ship_words[offset + 1U]);
    return DeuterosAmigaStarContextEon{index, first_ship,
        0x13008U + index * 2U, 0x13024U + index * 2U, 0x1303aU + index * 2U};
}

// $20f04 adds the selected local site to $13126, then indexes the
// $f6-byte records at $13810. $20f3e admits level 8 or greater.
struct DeuterosAmigaSiteSelectionEon {
    std::uint16_t record_index = 0;
    std::uint32_t record_address = 0, availability_word = 0;
    std::uint8_t panel_mode = 0;
    bool flagged = false;
};

[[nodiscard]] constexpr std::optional<DeuterosAmigaSiteSelectionEon>
resolve_deuteros_amiga_site_selection(std::uint16_t star, std::uint16_t local,
    std::span<const std::uint8_t> first_ship_words,
    std::span<const std::uint8_t> site_counts, std::uint8_t level,
    std::uint8_t flags) noexcept {
    if (site_counts.size() != 10 || star >= site_counts.size()
        || local >= site_counts[star]) return std::nullopt;
    const auto context = resolve_deuteros_amiga_star_context(star, first_ship_words);
    if (!context) return std::nullopt;
    const auto index = static_cast<std::uint32_t>(context->first_ship) + local;
    // The resource pass at $368cc visits 49 pairs of $f6-byte records.
    if (index >= 98U) return std::nullopt;
    return DeuterosAmigaSiteSelectionEon{
        static_cast<std::uint16_t>(index), 0x13810U + index * 0xf6U,
        0x1305eU + index * 2U,
        static_cast<std::uint8_t>(level < 8 ? 0 : level == 9 ? 2 : 1),
        (flags & 0x80U) != 0};
}

[[nodiscard]] constexpr std::optional<DeuterosAmigaPlanetSelectorEon>
resolve_deuteros_amiga_planet_selector(std::uint8_t input, std::uint16_t current,
    std::span<const std::uint8_t> counts) noexcept {
    // The nine groups cover the 160 entries before the direct-index branch.
    if (counts.size() != 9) return std::nullopt;
    unsigned total = 0;
    for (const auto count : counts) total += count;
    if (total != 0xa0U) return std::nullopt;
    unsigned index = 0;
    if (input >= 0xa0U) {
        index = input - 0xa0U;
    } else {
        unsigned remaining = input;
        while (index < counts.size() && remaining >= counts[index]) {
            remaining -= counts[index];
            ++index;
        }
        if (index == counts.size()) return std::nullopt;
    }
    return DeuterosAmigaPlanetSelectorEon{static_cast<std::uint16_t>(index), index != current};
}

} // namespace eon
