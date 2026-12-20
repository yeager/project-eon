#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosSecondarySaveRow {
    std::uint16_t word_at_0 = 0;
    std::uint8_t byte_at_6 = 0;
    std::uint8_t byte_at_8 = 0;
};

using MillenniumDosSecondarySaveTable = std::array<MillenniumDosSecondarySaveRow, 38>;

// $c8b6..$c8cc restores a separate table from the $98-byte file block.
[[nodiscard]] inline std::optional<MillenniumDosSecondarySaveTable>
capture_millennium_dos_secondary_save_table(const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    for (unsigned at = 0xc8a9; at < 0xc8ce; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at))
            != game[at - 0x100U]) return std::nullopt;
    MillenniumDosSecondarySaveTable table{};
    for (unsigned i = 0; i < table.size(); ++i) {
        const unsigned at = 0x5dd2U + 0x0cU * i;
        const auto lo = memory.read_dos_owned_byte(cs, at);
        const auto hi = memory.read_dos_owned_byte(cs, at + 1U);
        const auto a = memory.read_dos_owned_byte(cs, at + 6U);
        const auto b = memory.read_dos_owned_byte(cs, at + 8U);
        if (!lo || !hi || !a || !b) return std::nullopt;
        table[i] = {static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)), *a, *b};
    }
    return table;
}

// Preserve the rest of the supplied template, including all unknown fields.
[[nodiscard]] inline std::vector<std::uint8_t> project_millennium_dos_secondary_save_table(
    const MillenniumDosSaveSession& save, const MillenniumDosSecondarySaveTable& table) {
    constexpr unsigned start = 0x212b;
    std::vector<std::uint8_t> bytes(save.serialized_bytes().begin(), save.serialized_bytes().end());
    for (unsigned i = 0; i < table.size(); ++i) {
        const unsigned at = start + i * 4U;
        bytes.at(at) = static_cast<std::uint8_t>(table[i].word_at_0);
        bytes.at(at + 1U) = static_cast<std::uint8_t>(table[i].word_at_0 >> 8U);
        bytes.at(at + 2U) = table[i].byte_at_6;
        bytes.at(at + 3U) = table[i].byte_at_8;
    }
    return bytes;
}

} // namespace eon
