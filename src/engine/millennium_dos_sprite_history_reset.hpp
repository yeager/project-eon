#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// $7b47 resets the sprite history and copies a selector's record from
// $7aab. The caller must establish DS=CS and the $7b47 entry. The jump to
// $7a9d remains pending. Bytes before $db4b and after the copied record
// are untouched, including the uninitialized $db48..$db4a padding.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch>
plan_millennium_dos_sprite_history_reset(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t ds,
    std::uint16_t instruction, std::uint8_t selector) {
    if (!cs || ds != cs || instruction != 0x7b47 || selector < 8 || selector > 46
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (unsigned at = 0x7aab; at < 0x7b6f; ++at)
        if (byte(at) != game[at - 0x100U]) return std::nullopt;
    const unsigned record = 0x7aabU + (selector - 8U) * 4U;
    const auto count = byte(record);
    if (!count || *count > 3) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-sprite-history-reset-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda09, 0); put(0xda39, 0); put(0xdb4b, 0); put(0xda0a, *count);
    for (unsigned i = 0; i < *count; ++i) {
        const auto value = byte(record + 1U + i);
        if (!value) return std::nullopt;
        put(0xdb4cU + i, *value);
    }
    return effects;
}

} // namespace eon
