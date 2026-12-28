#pragma once
#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"
#include <cstdint>
#include <optional>

namespace eon {

struct ShuttleRecordPrefix {
    std::uint32_t a2, a1, next;
    std::uint16_t d5, d6, word;
    bool draw;
};

// Stop at the next drawing call or at the following record branch.
inline std::optional<ShuttleRecordPrefix> shuttle_record_prefix(
    const NativeRuntimeMemory& memory, std::uint32_t record) {
    if (record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18) return std::nullopt;
    const auto code = memory.read_linear_range(0x3021a, 0x3e);
    const auto word = memory.read_linear_range(record + 0x16, 2);
    const auto table = memory.read_linear_range(0x20a74, 4);
    if (!code || !word || !table || to_hex(sha256(*code)) !=
        "7dbf864fa1a420cf8d019292b9eb36d53ad41482353517fe66dad08f26d74739"
        || to_hex(sha256(*table)) != "7cb4a1b134a783150584ac8d63f30c1893df6332b70cd77626d9551898d539df")
        return std::nullopt;
    const auto value = static_cast<std::uint16_t>(((*word)[0] << 8) | (*word)[1]);
    const bool draw = (value & 0xc000) != 0;
    return ShuttleRecordPrefix{record + 0x18, 0x20a78, draw ? 0x3023cU : 0x30252U,
        0x200, 0x8100, value, draw};
}

} // namespace eon
