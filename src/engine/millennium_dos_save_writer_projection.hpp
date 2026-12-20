#pragma once

#include "data/sha256.hpp"
#include "data/millennium_dos_game_data.hpp"
#include "engine/native_runtime_memory.hpp"
#include "engine/millennium_dos_save_far_block.hpp"

namespace eon {

struct MillenniumDosSaveWriterMissingByte {
    std::size_t stream_offset = 0;
    std::uint16_t segment = 0, offset = 0;
};

// Model the English $c6ea..$c7e4 writer into memory only. This is the
// writer's byte stream, including its non-inverse scratch and raw blocks.
// The caller remains responsible for establishing a complete live state.
[[nodiscard]] inline std::optional<std::vector<std::optional<std::uint8_t>>>
inspect_millennium_dos_save_writer(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::optional<MillenniumDosSaveWriterMissingByte>* first_missing = nullptr) {
    if (first_missing) first_missing->reset();
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, end] : {std::pair{0xc675U, 0xc6d5U}, {0xc6eaU, 0xc7e5U}})
        for (unsigned at = start; at < end; ++at)
            if (byte(at) != game[at - 0x100U]) return std::nullopt;
    std::vector<std::optional<std::uint8_t>> out;
    out.reserve(MillenniumDosSaveLayout::serialized_size);
    const auto append = [&](unsigned at, unsigned size) {
        for (unsigned i = 0; i < size; ++i) {
            if (at + i > 0xffffU) return false;
            const auto value = byte(at + i);
            if (!value && first_missing && !*first_missing)
                *first_missing = MillenniumDosSaveWriterMissingByte{
                    out.size(), cs, static_cast<std::uint16_t>(at + i)};
            out.push_back(value);
        }
        return true;
    };
    if (byte(0x2fb0) != 0x56 || byte(0x2fb1) != 0 || !append(0x2fb0, 2)) return std::nullopt;
    // $c6f7 writes $56 at $db47 before the $da02 transfer.
    if (!append(0xda02, 0x145)) return std::nullopt;
    out.push_back(0x56);
    if (!append(0x93bb, 4)) return std::nullopt;
    const auto lo = byte(0x112), hi = byte(0x113), sl = byte(0x114), sh = byte(0x115);
    if (!lo || !hi || !sl || !sh) return std::nullopt;
    const auto offset = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto segment = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
    if (!millennium_dos_save_far_range_is_separate(cs, segment, offset)) return std::nullopt;
    for (unsigned i = 0; i < 0xa50U; ++i) {
        const auto at = static_cast<std::uint16_t>(offset + i);
        const auto value = memory.read_dos_owned_byte(segment, at);
        if (!value && first_missing && !*first_missing)
            *first_missing = MillenniumDosSaveWriterMissingByte{out.size(), segment, at};
        out.push_back(value);
    }
    if (!append(0x12cc, 0x14f8) || !append(0x2aa2, 3) || !append(0x27fc, 0x14))
        return std::nullopt;
    // $c695 fills 61 words. The remaining six bytes of the $80-byte
    // scratch write retain the preexisting contents of $c56c.
    for (const auto& [base, count] : {std::pair{0x2aa6U, 38U}, {0x281cU, 7U},
             {0x29f8U, 2U}, {0x28e0U, 10U}, {0x2a30U, 4U}})
        for (unsigned i = 0; i < count; ++i)
            if (!append(base + i * 0x1cU + 6U, 2)) return std::nullopt;
    if (!append(0xc56cU + 122U, 6)) return std::nullopt;
    for (unsigned i = 0; i < 38; ++i) {
        const unsigned at = 0x5dd2U + 0x0cU * i;
        if (!append(at, 2) || !append(at + 6U, 1) || !append(at + 8U, 1)) return std::nullopt;
    }
    for (unsigned at = 0xdb1c; at < 0xdb54; ++at) {
        if (at == 0xdb47) out.push_back(0x56);
        else if (!append(at, 1)) return std::nullopt;
    }
    if (!append(0xdb19, 3) || !append(0x97c2, 0x260)) return std::nullopt;
    for (unsigned i = 0; i < 38; ++i) {
        const unsigned at = 0x2aa6U + 0x1cU * i;
        if (!append(at, 2) || !append(at + 4U, 2)) return std::nullopt;
    }
    for (unsigned i = 0; i < 38; ++i)
        if (!append(0x2aa6U + 0x1cU * i + 8U, 2)) return std::nullopt;
    if (out.size() != MillenniumDosSaveLayout::serialized_size) return std::nullopt;
    return out;
}

// A byte stream is exportable only when every source byte is owned.
[[nodiscard]] inline std::optional<std::vector<std::uint8_t>>
project_millennium_dos_save_writer(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs) {
    const auto inspected = inspect_millennium_dos_save_writer(game, memory, cs);
    if (!inspected) return std::nullopt;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(inspected->size());
    for (const auto value : *inspected) {
        if (!value) return std::nullopt;
        bytes.push_back(*value);
    }
    return bytes;
}

} // namespace eon
