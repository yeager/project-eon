#pragma once

#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"

#include <span>

namespace eon {

// The prefix ends at the first $05f7 call, before any list drawing.
struct MillenniumDosF4ListPrefix {
    bool accepted = false;
    std::string error;
    std::uint16_t next_instruction = 0, next_target = 0;
    std::uint16_t si = 0, saved_ax = 0, list = 0, count = 0;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] inline MillenniumDosF4ListPrefix prepare_millennium_dos_f4_list_prefix(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, std::uint16_t caller) {
    MillenniumDosF4ListPrefix out;
    out.error = "F4 list prefix requires the owned $ba6c caller and original table";
    if (!segment || instruction != 0x9dd5 || caller != 0xba6c || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto read = [&](std::uint16_t address) {
        return memory.read_dos_owned_byte(segment, address);
    };
    const auto word = [&](std::uint16_t address) -> std::optional<std::uint16_t> {
        if (address == 0xffff) return std::nullopt;
        const auto lo = read(address), hi = read(static_cast<std::uint16_t>(address + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (*hi << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x9dd5U, 0x5bU}, {0xba64U, 8U}}) {
        for (unsigned i = 0; i < size; ++i)
            if (read(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    }
    if (read(0xda13) != 7 || word(0x2818) != 0x2aa6 || word(0x281a) != 0x26)
        return out;
    std::array<std::uint16_t, 6> layout{};
    for (unsigned i = 0; i < layout.size(); ++i) {
        const auto value = word(static_cast<std::uint16_t>(0x97b6U + 2U * i));
        if (!value || *value != static_cast<std::uint16_t>(
                game[0x96b6U + 2U * i] | (game[0x96b7U + 2U * i] << 8U))) return out;
        layout[i] = *value;
    }
    out.effects = {"millennium-dos-f4-list-prefix-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t address, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, address}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = MemoryTransferElementWidth::byte;
    const auto word_width = MemoryTransferElementWidth::word;
    put(0x9726, 7, word_width);
    put(0x972a, 0x2aa6, word_width);
    put(0x972e, 0x26, word_width);
    for (unsigned i = 0; i < 5; ++i)
        put(static_cast<std::uint16_t>(0x9758U + 2U * i), layout[i], word_width);
    put(0x7c13, layout[5], word_width);
    put(0x9ccf, 8, byte);
    put(0x9cd0, static_cast<std::uint8_t>(8U + layout[3]), byte);
    put(0x7c16, 0x0f, byte);
    out.next_instruction = 0x9e30;
    out.next_target = 0x05f7;
    out.si = 0x7c12;
    out.saved_ax = layout[5];
    out.list = 0x2aa6;
    out.count = 0x26;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
