#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"
#include <algorithm>

namespace eon {

struct MillenniumDosSaveDirectBlock {
    std::uint16_t runtime_offset;
    std::uint16_t file_offset;
    std::uint16_t size;
};

// Only direct CS-relative reads. The DS:DX transfer at $c835 is excluded.
inline constexpr std::array<MillenniumDosSaveDirectBlock, 5> millennium_dos_save_direct_blocks{{
    {0x12cc, 0x0b9c, 0x14f8}, {0x2aa2, 0x2094, 3}, {0xdb1c, 0x21c3, 0x38},
    {0xdb19, 0x21fb, 3}, {0x97c2, 0x21fe, 0x260}
}};
using MillenniumDosSaveDirectData = std::array<std::vector<std::uint8_t>, 5>;

[[nodiscard]] inline std::optional<MillenniumDosSaveDirectData>
capture_millennium_dos_save_direct_blocks(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    for (const auto& [start, size] : {std::pair{0xc83cU, 0x16U}, {0xc8ceU, 0x24U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return std::nullopt;
    MillenniumDosSaveDirectData blocks;
    for (unsigned i = 0; i < blocks.size(); ++i) {
        const auto block = millennium_dos_save_direct_blocks[i];
        blocks[i].reserve(block.size);
        for (unsigned j = 0; j < block.size; ++j) {
            const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(block.runtime_offset + j));
            if (!value) return std::nullopt;
            blocks[i].push_back(*value);
        }
    }
    return blocks;
}

[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
project_millennium_dos_save_direct_blocks(const MillenniumDosSaveSession& save,
    const MillenniumDosSaveDirectData& blocks) {
    for (unsigned i = 0; i < blocks.size(); ++i)
        if (blocks[i].size() != millennium_dos_save_direct_blocks[i].size) return std::nullopt;
    std::vector<std::uint8_t> bytes(save.serialized_bytes().begin(), save.serialized_bytes().end());
    for (unsigned i = 0; i < blocks.size(); ++i) {
        const auto at = millennium_dos_save_direct_blocks[i].file_offset;
        std::copy(blocks[i].begin(), blocks[i].end(), bytes.begin() + at);
    }
    return bytes;
}

} // namespace eon
