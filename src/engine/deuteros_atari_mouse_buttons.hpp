#pragma once

#include <cstdint>
#include <optional>

namespace eon {

struct DeuterosAtariMouseButtons {
    std::uint16_t status_1356c = 0;
    std::uint8_t flags_13574 = 0;
};

// Project the relative mouse header through the installed source handler.
// The remaining flag bits belong to other source services.
[[nodiscard]] inline std::optional<DeuterosAtariMouseButtons>
project_deuteros_atari_mouse_buttons(const std::uint8_t header,
    const std::uint8_t previous_flags) {
    if ((header & 0xfcU) != 0xf8U) return std::nullopt;
    const auto status = static_cast<std::uint16_t>(((header & 1U) << 1U)
        | ((header & 2U) >> 1U));
    return DeuterosAtariMouseButtons{status, static_cast<std::uint8_t>(
        (previous_flags & 0x7fU) | (status ? 0x80U : 0U))};
}

} // namespace eon
