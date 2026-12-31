#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace eon {

struct MillenniumDosConsoleKey {
    std::array<std::uint8_t, 2> bytes{};
    unsigned size = 0;
};

// BIOS-compatible bytes for keys used by the recovered map interface.
// Modified keys and other printable keys remain explicit boundaries.
inline constexpr std::optional<MillenniumDosConsoleKey> millennium_dos_console_key(
    const std::uint8_t scan, const bool modified) {
    if (modified) return std::nullopt;
    if ((scan >= 0x3b && scan <= 0x44) || scan == 0x47 || scan == 0x48
        || scan == 0x49 || scan == 0x4b || scan == 0x4d || scan == 0x4f
        || scan == 0x50 || scan == 0x51 || scan == 0x52 || scan == 0x53)
        return MillenniumDosConsoleKey{{0, scan}, 2};
    switch (scan) {
    case 0x01: return MillenniumDosConsoleKey{{27, 0}, 1};
    case 0x0e: return MillenniumDosConsoleKey{{8, 0}, 1};
    case 0x0f: return MillenniumDosConsoleKey{{9, 0}, 1};
    case 0x1c: return MillenniumDosConsoleKey{{13, 0}, 1};
    case 0x39: return MillenniumDosConsoleKey{{32, 0}, 1};
    default: return std::nullopt;
    }
}

// Unsupported host keys still reach the game keyboard IRQ. They have no
// admitted console encoding and must not obstruct subsequent console input.
inline bool enqueue_millennium_dos_console_key(std::vector<std::uint8_t>& queue,
    const std::uint8_t scan, const bool modified) {
    const auto key = millennium_dos_console_key(scan, modified);
    constexpr std::size_t capacity = 30;
    if (!key || key->size > capacity || queue.size() > capacity - key->size) return false;
    for (unsigned i = 0; i < key->size; ++i) queue.push_back(key->bytes[i]);
    return true;
}

// DOS console Ctrl+K produces the single control byte $0b.
inline bool enqueue_millennium_dos_console_control_k(std::vector<std::uint8_t>& queue,
    std::uint8_t scan, bool control, bool other_modifier) {
    if (scan != 0x25 || !control || other_modifier || queue.size() >= 30) return false;
    queue.push_back(0x0b);
    return true;
}

} // namespace eon
