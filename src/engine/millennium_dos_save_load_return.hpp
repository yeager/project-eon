#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosSaveLoadReturn {
    std::uint16_t next_instruction = 0, stack_offset = 0;
};

// Shared $9cdd body. The caller must establish the callback return frame.
[[nodiscard]] inline bool rebuild_millennium_dos_save_load_indexes(
    NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game,
    std::optional<std::pair<std::uint16_t, std::uint16_t>> protected_stack = std::nullopt) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, size] : {std::pair{0xc955U, 3U}, {0xc974U, 0x0cU},
            {0x9cddU, 0x3cU}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    unsigned complete = 0;
    std::array<std::uint8_t, 3> bits{};
    for (unsigned row = 0; row < 23; ++row) {
        const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x281cU + row * 0x1cU + 7U));
        if (!value) return false;
        if (*value >= 0x64U) {
            ++complete;
            bits[row / 8U] |= static_cast<std::uint8_t>(0x80U >> (row % 8U));
        }
    }
    NativeRuntimeEffectBatch effects{"millennium-save-indexes-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at))) return false;
        const unsigned physical = static_cast<unsigned>(cs) * 16U + at;
        if (protected_stack) {
            const unsigned stack = static_cast<unsigned>(protected_stack->first) * 16U + protected_stack->second;
            if (physical >= stack && physical < stack + 4U) return false;
        }
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        return true;
    };
    if (!put(0x2aa0, static_cast<std::uint8_t>(complete)) || !put(0x2aa1, 0)) return false;
    for (unsigned i = 0; i < bits.size(); ++i)
        if (!put(0x2aa2U + i, bits[i])) return false;
    return put(0xda1b, 1) && memory.apply(effects).accepted;
}

// $c955 tail-jumps to $9cdd. Model its index rebuild, RET to $c974
// and the flag store before the cursor call at $c979. The two owned
// stack words establish the specific $76cf file-access callback path.
[[nodiscard]] inline std::optional<MillenniumDosSaveLoadReturn>
restore_millennium_dos_save_load_indexes(NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, std::uint16_t ss, std::uint16_t sp) {
    if (!cs || !ss || sp > 0xfffcU || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (const auto& [start, size] : {std::pair{0xc955U, 3U}, {0xc974U, 0x0cU},
            {0x9cddU, 0x3cU}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return std::nullopt;
    const auto stack_word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (stack_word(sp) != 0xc974 || stack_word(sp + 2U) != 0x76e9) return std::nullopt;
    if (!rebuild_millennium_dos_save_load_indexes(memory, cs, game, std::pair{ss, sp}))
        return std::nullopt;
    return MillenniumDosSaveLoadReturn{0xc979, static_cast<std::uint16_t>(sp + 2U)};
}

// After the $c979 cursor call returns, $c97c pops the outer return
// address into AX and jumps to $7455. Cursor effects belong to its service.
[[nodiscard]] inline std::optional<MillenniumDosSaveLoadReturn>
finish_millennium_dos_save_load_return(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, std::uint16_t ss, std::uint16_t sp,
    bool cursor_call_returned) {
    if (!cursor_call_returned || !cs || !ss || sp > 0xfffdU || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (unsigned i = 0; i < 0x0c; ++i)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc974U + i))
            != game[0xc974U + i - 0x100U]) return std::nullopt;
    if (memory.read_dos_owned_byte(ss, sp) != 0xe9
        || memory.read_dos_owned_byte(ss, static_cast<std::uint16_t>(sp + 1U)) != 0x76)
        return std::nullopt;
    return MillenniumDosSaveLoadReturn{0x7455, static_cast<std::uint16_t>(sp + 2U)};
}

} // namespace eon
