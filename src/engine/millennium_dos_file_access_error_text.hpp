#pragma once

#include "engine/millennium_dos_file_access_error_message.hpp"
#include "engine/millennium_dos_file_panel_entry.hpp"

namespace eon {

struct MillenniumDosFileAccessErrorTextOperation {
    std::uint16_t offset = 0, size = 0;
    bool text = false;
};

// Inspect the exact indexed stream requested after the error rectangle.
// The operations describe source ranges only. Rendering and localization
// must complete before the caller acknowledges the $0666 return.
[[nodiscard]] inline std::optional<std::vector<MillenniumDosFileAccessErrorTextOperation>>
plan_millennium_dos_file_access_error_text(const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> bank, std::uint16_t bank_segment,
    std::uint16_t cs, std::span<const std::uint8_t> game,
    const MillenniumDosFileAccessContinuation& returned, MillenniumDosFilePanelStep call) {
    const auto selected = select_millennium_dos_file_access_error_message(memory, cs, game, returned);
    if (!selected || !bank_segment || call.instruction != 0xc66c || call.target != 0x0666
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return std::nullopt;
    const unsigned entry = selected->message * 2U;
    const auto start = static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U));
    const unsigned expected = selected->message == 0x187 ? 0x2b15U
        : selected->message == 0x188 ? 0x2b2aU : 0x2b4eU;
    if (start != expected
        || memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(entry)) != bank[entry]
        || memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(entry + 1U)) != bank[entry + 1U])
        return std::nullopt;
    std::vector<MillenniumDosFileAccessErrorTextOperation> operations;
    for (unsigned p = start; p < start + 64U && p < bank.size();) {
        const auto op = bank[p];
        if (memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p)) != op) return std::nullopt;
        if (!op) return operations;
        if (op == 0x10 || op == 0x11 || op == 0x16) {
            const unsigned size = op == 0x16 ? 3U : 2U;
            if (p + size > bank.size() || p + size > start + 64U) return std::nullopt;
            for (unsigned i = 1; i < size; ++i)
                if (memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p + i)) != bank[p + i])
                    return std::nullopt;
            operations.push_back({static_cast<std::uint16_t>(p), static_cast<std::uint16_t>(size), false});
            p += size;
        } else {
            if (op < 0x20) return std::nullopt;
            const unsigned first = p;
            while (p < bank.size() && p < start + 64U && bank[p] >= 0x20) {
                if (memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p)) != bank[p])
                    return std::nullopt;
                ++p;
            }
            operations.push_back({static_cast<std::uint16_t>(first), static_cast<std::uint16_t>(p - first), true});
        }
    }
    return std::nullopt;
}

} // namespace eon
