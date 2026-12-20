#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_save_session.hpp"
#include "engine/native_runtime_memory.hpp"
#include <algorithm>

namespace eon {

struct MillenniumDosSaveFarBlock {
    std::uint16_t segment = 0, offset = 0;
    std::vector<std::uint8_t> bytes;
};

// The loader and writer use a far transfer while changing CS-relative
// bytes. Protect the entire CS segment until allocation lifetime is proven.
[[nodiscard]] inline bool millennium_dos_save_far_range_is_separate(
    std::uint16_t cs, std::uint16_t segment, std::uint16_t offset) {
    if (!cs || !segment || static_cast<unsigned>(offset) + 0x0a50U > 0x10000U) return false;
    const std::uint32_t cs_begin = static_cast<std::uint32_t>(cs) << 4U;
    const std::uint32_t begin = (static_cast<std::uint32_t>(segment) << 4U) + offset;
    const std::uint32_t end = begin + 0x0a50U;
    constexpr std::uint32_t protected_end = 0x10000U;
    return cs_begin + protected_end <= 0x100000U && end <= 0x100000U
        && !(begin < cs_begin + protected_end && cs_begin < end)
        && !(begin < 0xc0000U && 0xa0000U < end);
}

// $c835 uses LDS DX,[CS:$0112] before the $0a50-byte read.
[[nodiscard]] inline std::optional<MillenniumDosSaveFarBlock>
capture_millennium_dos_save_far_block(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    for (unsigned at = 0xc829; at < 0xc83c; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) != game[at - 0x100U])
            return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(cs, 0x112);
    const auto hi = memory.read_dos_owned_byte(cs, 0x113);
    const auto sl = memory.read_dos_owned_byte(cs, 0x114);
    const auto sh = memory.read_dos_owned_byte(cs, 0x115);
    if (!lo || !hi || !sl || !sh) return std::nullopt;
    MillenniumDosSaveFarBlock result;
    result.offset = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    result.segment = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
    if (!millennium_dos_save_far_range_is_separate(cs, result.segment, result.offset))
        return std::nullopt;
    result.bytes.reserve(0xa50);
    for (unsigned i = 0; i < 0xa50U; ++i) {
        const auto value = memory.read_dos_owned_byte(result.segment, static_cast<std::uint16_t>(result.offset + i));
        if (!value) return std::nullopt;
        result.bytes.push_back(*value);
    }
    return result;
}

[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
project_millennium_dos_save_far_block(const MillenniumDosSaveSession& save,
    const MillenniumDosSaveFarBlock& block) {
    if (block.bytes.size() != 0xa50U) return std::nullopt;
    std::vector<std::uint8_t> bytes(save.serialized_bytes().begin(), save.serialized_bytes().end());
    std::copy(block.bytes.begin(), block.bytes.end(), bytes.begin() + 0x14c);
    return bytes;
}

} // namespace eon
