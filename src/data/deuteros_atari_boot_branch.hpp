#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// MC68000 BRA uses the instruction address plus two as its PC base.
// The zero byte selects a signed word extension on this CPU.
[[nodiscard]] constexpr std::optional<std::uint16_t> deuteros_atari_boot_branch_target(
    std::span<const std::uint8_t> sector) noexcept {
    if (sector.size() < 4 || sector[0] != 0x60) return std::nullopt;
    const unsigned raw = sector[1] ? sector[1]
        : (static_cast<unsigned>(sector[2]) << 8U) | sector[3];
    const int displacement = sector[1]
        ? (raw >= 0x80U ? static_cast<int>(raw) - 0x100 : static_cast<int>(raw))
        : (raw >= 0x8000U ? static_cast<int>(raw) - 0x10000 : static_cast<int>(raw));
    const int target = 2 + displacement;
    if (target < 0 || target >= 512 || (target & 1) != 0
        || static_cast<std::size_t>(target) >= sector.size()) return std::nullopt;
    return static_cast<std::uint16_t>(target);
}

} // namespace eon
