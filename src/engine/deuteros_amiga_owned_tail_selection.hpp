#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <optional>

namespace eon {

// Reads the second $20118 invocation after the first MoveSprite and the
// caller's two word stores. The caller must separately own that transition.
struct DeuterosAmigaOwnedRepeatedTailSelection {
    std::array<std::uint32_t, 8> addresses{
        {0x1ffc8, 0x1ee10, 0x1ffca, 0x1ffcc, 0x1ffce, 0x1ee12, 0x1ffd0, 0x1ffd2}};
    std::array<std::uint16_t, 8> words{};
};

[[nodiscard]] inline std::optional<DeuterosAmigaOwnedRepeatedTailSelection>
read_deuteros_amiga_owned_repeated_tail_selection(const NativeRuntimeMemory& memory) {
    const auto matches = [&](const std::uint32_t address, const std::size_t length,
                             const char* hash) {
        const auto bytes = memory.read_linear_range(address, length);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x20118, 168,
            "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3")
        || !matches(0x20202, 16,
            "8c719091ec13006e228b1bf299dc019163d7e01da47b7a0c068d6fa7c52c36d5"))
        return std::nullopt;
    DeuterosAmigaOwnedRepeatedTailSelection selection;
    for (std::size_t i = 0; i < selection.addresses.size(); ++i) {
        const auto bytes = memory.read_linear_range(selection.addresses[i], 2);
        if (!bytes) return std::nullopt;
        selection.words[i] = static_cast<std::uint16_t>(
            (std::uint16_t{(*bytes)[0]} << 8U) | (*bytes)[1]);
    }
    if (selection.words[1] != 1 || selection.words[5] != 1) return std::nullopt;
    return selection;
}

struct DeuterosAmigaOwnedTailSourceTable {
    std::array<std::uint32_t, 2> addresses{{0x12ff4, 0x12ff8}};
    std::array<std::uint32_t, 2> values{};
};

// The caller must first complete both MoveSprite passes and the final
// ChangeSprite wrapper. This reader supplies only local longword values.
[[nodiscard]] inline std::optional<DeuterosAmigaOwnedTailSourceTable>
read_deuteros_amiga_owned_tail_source_table(const NativeRuntimeMemory& memory) {
    const auto continuation = memory.read_linear_range(0x404d4, 28);
    const auto service = memory.read_linear_range(0x204c8, 50);
    if (!continuation || to_hex(sha256(*continuation)) !=
            "32a750150f115f5c012e99811313916078a8657c6100b50e92acadca0708965d"
        || !service || to_hex(sha256(*service)) !=
            "76f4163c15e6761168f1d267e3feae94f0430975efa75b1c3576d7b88947e596")
        return std::nullopt;
    DeuterosAmigaOwnedTailSourceTable table;
    for (std::size_t i = 0; i < table.addresses.size(); ++i) {
        const auto bytes = memory.read_linear_range(table.addresses[i], 4);
        if (!bytes) return std::nullopt;
        for (const auto byte : *bytes) table.values[i] = (table.values[i] << 8U) | byte;
        // The second value is copied as data here. A cold boot may leave it
        // zero; dereferencing it requires a separate ownership check.
        if ((i == 0 && !table.values[i])
            || (table.values[i] & 1U) || table.values[i] > 0xffffffU)
            return std::nullopt;
    }
    return table;
}

} // namespace eon
