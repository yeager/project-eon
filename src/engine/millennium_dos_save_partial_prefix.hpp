#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosSavePartialPrefix {
    // $db19..$db47 are overwritten by the later $db1c/$db19 reads.
    // Index 3 is excluded because $c826 restores its prior value.
    std::array<std::uint8_t, 0x117> status{};
    std::array<std::uint16_t, 5> interleaved{};
};

[[nodiscard]] inline std::optional<MillenniumDosSavePartialPrefix>
capture_millennium_dos_save_partial_prefix(const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    for (const auto& [start, size] : {std::pair{0xc814U, 0x15U}, {0xc85bU, 0x11U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return std::nullopt;
    MillenniumDosSavePartialPrefix result;
    for (unsigned i = 0; i < result.status.size(); ++i) {
        if (i == 3) continue;
        const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xda02U + i));
        if (!value) return std::nullopt;
        result.status[i] = *value;
    }
    for (unsigned i = 0; i < result.interleaved.size(); ++i) {
        const auto at = static_cast<std::uint16_t>(0x27feU + 6U * i);
        const auto lo = memory.read_dos_owned_byte(cs, at);
        const auto hi = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        result.interleaved[i] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    }
    return result;
}

[[nodiscard]] inline std::vector<std::uint8_t> project_millennium_dos_save_partial_prefix(
    const MillenniumDosSaveSession& save, const MillenniumDosSavePartialPrefix& prefix) {
    std::vector<std::uint8_t> bytes(save.serialized_bytes().begin(), save.serialized_bytes().end());
    for (unsigned i = 0; i < prefix.status.size(); ++i)
        if (i != 3) bytes[2U + i] = prefix.status[i];
    for (unsigned i = 0; i < prefix.interleaved.size(); ++i) {
        const unsigned at = 0x2099U + 4U * i;
        bytes[at] = static_cast<std::uint8_t>(prefix.interleaved[i]);
        bytes[at + 1U] = static_cast<std::uint8_t>(prefix.interleaved[i] >> 8U);
    }
    return bytes;
}

} // namespace eon
