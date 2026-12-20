#pragma once

#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaAudioInitWrite {
    std::uint32_t instruction, address;
    std::uint16_t value;
};
struct MillenniumAmigaAudioInitPrefix {
    std::array<MillenniumAmigaAudioInitWrite, 6> writes;
    std::uint32_t next_instruction = 0, return_address = 0;
};

// Describe the source writes only. The runtime owns the device policy and
// must validate the caller's return slot before consuming the RTS.
[[nodiscard]] inline std::optional<MillenniumAmigaAudioInitPrefix>
millennium_amiga_audio_init_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t return_address) {
    if (entry != 0x494f4 || return_address != 0x4942c || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x84f4, 0x32))) !=
            "fff3081f6d4e387fb87aa4a2f38c3ab6a888ba76ed1e4f7501e0eaa6d56d9e02")
        return std::nullopt;
    return MillenniumAmigaAudioInitPrefix{{{{0x494f4, 0xdff096, 0xf},
        {0x494fc, 0xdff09e, 0xff}, {0x49504, 0xdff0a8, 0},
        {0x4950c, 0xdff0b8, 0}, {0x49514, 0xdff0c8, 0},
        {0x4951c, 0xdff0d8, 0}}}, 0x49524, return_address};
}

} // namespace eon
