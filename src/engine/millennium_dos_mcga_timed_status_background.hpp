#pragma once

#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"

#include <array>

namespace eon {

// $abe6 clears 512 bytes. $acc9 copies 256 bytes from $a842 for
// MCGA when at least eleven units remain. Otherwise $ac3b consumes
// two words per row and sets two words of colour $0c0c.
[[nodiscard]] inline std::optional<std::array<std::uint8_t, 512>>
millennium_dos_mcga_timed_status_background(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t remaining) {
    if (!cs || !remaining || game.size() != 54391 || to_hex(sha256(game)) !=
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || memory.read_dos_owned_byte(cs, 0xda05) != 1) return std::nullopt;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xabe6U, 0x1fU}, {0xac05U, 0xf1U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return std::nullopt;
    std::array<std::uint8_t, 512> result{};
    if (remaining >= 11) {
        for (unsigned i = 0; i < 256; ++i) {
            const auto v = byte(0xa842U + i);
            if (!v) return std::nullopt;
            result[i] = *v;
        }
    } else {
        for (unsigned row = 0; row < remaining; ++row) {
            const auto index = word(0xa65cU + row * 4U);
            const auto mask = word(0xa65eU + row * 4U);
            if (!index || !mask || !*mask) return std::nullopt;
            {
                const auto swapped = static_cast<std::uint16_t>((*mask << 8U) | (*mask >> 8U));
                unsigned bit = 0;
                while (bit < 16 && !(swapped & (0x8000U >> bit))) ++bit;
                const auto dest = static_cast<unsigned>(*index) * 16U + bit;
                if (bit == 16 || dest + 17U >= result.size()) return std::nullopt;
                result[dest] = result[dest + 1U] = result[dest + 16U] = result[dest + 17U] = 0x0c;
            }
        }
    }
    return result;
}

} // namespace eon
