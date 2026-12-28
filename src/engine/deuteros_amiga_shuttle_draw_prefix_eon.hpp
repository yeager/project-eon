#pragma once

#include "engine/deuteros_amiga_shuttle_record_prefix.hpp"
#include <cstdint>
#include <optional>

namespace eon {

// Register words at the next boundary. Upper data-register halves are unknown.
struct DeuterosShuttleDrawPrefixEon {
    std::uint32_t next;
    std::optional<std::uint16_t> d0_word;
    std::uint16_t d3_word, d5_word, d6_word, d7_word;
    bool draw;
};

// The admitted new-shuttle caller has D7.w=0, so DBRA exits on its first
// iteration. Stop before MOVEM/JSR or before the post-loop record accesses.
[[nodiscard]] inline std::optional<DeuterosShuttleDrawPrefixEon>
deuteros_shuttle_draw_prefix_eon(const NativeRuntimeMemory& memory,
                                 std::uint32_t record) {
    const auto prefix = shuttle_record_prefix(memory, record);
    const auto tail = memory.read_linear_range(0x30252, 0x0c);
    if (!prefix || !tail || to_hex(sha256(*tail)) !=
        "809384a980665c32e7e2e18745e1c39bf9b5a9d49f1d08b69fa513e751508fe7")
        return std::nullopt;
    const auto masked = static_cast<std::uint16_t>(prefix->word & 0xc000U);
    if (!prefix->draw) {
        return DeuterosShuttleDrawPrefixEon{0x30258, std::nullopt, 0, 0x400, 0x8100, 0xffff, false};
    }
    const auto rotated = static_cast<std::uint16_t>((masked << 2U) | (masked >> 14U));
    const auto count = static_cast<std::uint16_t>((rotated & 0xff00U) | ((rotated - 1U) & 0xffU));
    return DeuterosShuttleDrawPrefixEon{0x30244, count, rotated, 0x200, 0x8300, 0, true};
}

} // namespace eon
