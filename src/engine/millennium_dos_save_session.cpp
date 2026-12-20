#include "engine/millennium_dos_save_session.hpp"

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

#include <stdexcept>

namespace eon {

std::optional<std::array<MillenniumDosStateTableEntry, MillenniumDosSaveLayout::state_table_count>>
capture_millennium_dos_state_table(const NativeRuntimeMemory& memory, const std::uint16_t game_segment,
                                  const std::span<const std::uint8_t> game) {
    if (!game_segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    // Verify the live loader and its three copy helpers in the same CS.
    for (const auto& [start, length] : {std::pair{0xc875U, 0x10U}, {0xc8f2U, 0x2aU},
                                       {0xc69fU, 0x0aU}, {0xc6b6U, 0x0dU}, {0xc6ccU, 9U}}) {
        for (unsigned i = 0; i < length; ++i)
            if (memory.read_dos_owned_byte(game_segment, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return std::nullopt;
    }
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(game_segment, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(game_segment, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    std::array<MillenniumDosStateTableEntry, MillenniumDosSaveLayout::state_table_count> entries{};
    for (unsigned i = 0; i < entries.size(); ++i) {
        const auto row = 0x2aa6U + i * static_cast<unsigned>(MillenniumDosSaveLayout::state_table_runtime_stride);
        const auto a = word(row), b = word(row + 4), c = word(row + 6), d = word(row + 8);
        if (!a || !b || !c || !d) return std::nullopt;
        entries[i] = {*a, *b, *c, *d};
    }
    return entries;
}

MillenniumDosSaveSession::MillenniumDosSaveSession(
    const std::span<const std::uint8_t> serialized)
    : serialized_(serialized.begin(), serialized.end())
    , layout_(parse_millennium_dos_save_layout(serialized_))
    , sha256_(to_hex(eon::sha256(serialized_))) {
}

const MillenniumDosStateTableEntry& MillenniumDosSaveSession::state_record(
    const std::size_t index) const {
    if (index >= layout_.state_table.size()) {
        throw std::out_of_range("Millennium DOS state-table index out of range");
    }
    return layout_.state_table[index];
}

std::span<const std::uint8_t> MillenniumDosSaveSession::opaque_bytes(
    const std::size_t offset, const std::size_t length) const {
    if (offset > serialized_.size() || length > serialized_.size() - offset) {
        throw std::out_of_range("Millennium DOS save range out of bounds");
    }
    return std::span<const std::uint8_t>(serialized_).subspan(offset, length);
}

std::vector<std::uint8_t> MillenniumDosSaveSession::project_state_table(
    const std::span<const MillenniumDosStateTableEntry> entries) const {
    if (entries.size() != MillenniumDosSaveLayout::state_table_count) {
        throw std::invalid_argument("Millennium DOS state-table count mismatch");
    }
    auto result = serialized_;
    const auto put = [&result](const std::size_t offset, const std::uint16_t value) {
        result.at(offset) = static_cast<std::uint8_t>(value);
        result.at(offset + 1) = static_cast<std::uint8_t>(value >> 8U);
    };
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto pair = MillenniumDosSaveLayout::state_table_offset_0_and_4_columns + i * 4;
        put(pair, entries[i].runtime_offset_0);
        put(pair + 2, entries[i].runtime_offset_4);
        put(MillenniumDosSaveLayout::state_table_offset_6_column + i * 2, entries[i].runtime_offset_6);
        put(MillenniumDosSaveLayout::state_table_offset_8_column + i * 2, entries[i].runtime_offset_8);
    }
    return result;
}

} // namespace eon
