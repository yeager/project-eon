#pragma once

#include <cstdint>

namespace eon {

struct DeuterosAmigaCiaPrefixState {
    std::uint32_t d0;
    std::uint8_t port;
    std::uint16_t sr;
};

// BSET of the port followed by MOVE.W to D0. MOVE.W replaces N/Z/V/C,
// preserving X and the upper status register; BSET's Z is overwritten.
[[nodiscard]] constexpr DeuterosAmigaCiaPrefixState translate_deuteros_amiga_cia_prefix(
    std::uint8_t port, std::uint16_t word, std::uint32_t d0, std::uint16_t sr = 0) noexcept {
    const auto flags = static_cast<std::uint16_t>(
        (word & 0x8000U ? 0x0008U : 0U) | (word == 0 ? 0x0004U : 0U));
    return {(d0 & 0xffff0000U) | word, static_cast<std::uint8_t>(port | 2U),
        static_cast<std::uint16_t>((sr & 0xfff0U) | flags)};
}

} // namespace eon
