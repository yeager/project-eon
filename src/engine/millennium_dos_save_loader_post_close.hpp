#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// Model only $c91f..$c958 after the DOS close wrapper has returned.
// The caller supplies the handle used by that returned call. DOS status
// is not tested by this source branch.
[[nodiscard]] inline bool restore_millennium_dos_save_loader_post_close(
    NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game,
    std::optional<std::uint16_t> returned_close_handle) {
    if (!cs || !returned_close_handle || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    for (const auto& [start, size] : {std::pair{0xc91cU, 0x3cU}, {0x596U, 0x11U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    const auto lo = memory.read_dos_owned_byte(cs, 0xda00);
    const auto hi = memory.read_dos_owned_byte(cs, 0xda01);
    const auto flags = memory.read_dos_owned_byte(cs, 0xda43);
    const auto flags_hi = memory.read_dos_owned_byte(cs, 0xda44);
    if (!lo || !hi || !flags || !flags_hi
        || static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)) != *returned_close_handle)
        return false;
    NativeRuntimeEffectBatch effects{"millennium-save-post-close-" + std::to_string(memory.revision()), true, {}};
    const auto set_row_byte = [&](unsigned row, std::uint8_t value) {
        const auto at = static_cast<std::uint16_t>(0x2aa7U + row * 0x1cU);
        if (!memory.read_dos_owned_byte(cs, at)) return false;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        return true;
    };
    if ((*flags & 0x40U) && !set_row_byte(2, 1)) return false;
    if (*flags & 0x04U)
        if (!set_row_byte(4, 3) || !set_row_byte(5, 0x86) || !set_row_byte(6, 0x86))
            return false;
    // Neither branch writes memory when both bits are clear.
    return effects.effects.empty() || memory.apply(effects).accepted;
}

} // namespace eon
