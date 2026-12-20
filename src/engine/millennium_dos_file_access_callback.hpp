#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosFileAccessCallback {
    std::uint8_t slot = 0;
    bool load = false;
    std::uint16_t next_instruction = 0;
};

// $76cf invokes the selected callback after the click and its display
// calls. The caller must establish that invocation. Admit only the eight
// source records for the four load and four save slots.
[[nodiscard]] inline std::optional<MillenniumDosFileAccessCallback>
enter_millennium_dos_file_access_callback(NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, bool callback_entered) {
    if (!callback_entered || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, size] : {std::pair{0x321fU, 0x40U}, {0x7511U, 0x10U}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return std::nullopt;
    const auto action = byte(0x75a9), slot = byte(0xda13);
    const auto callback_lo = byte(0x75aa), callback_hi = byte(0x75ab);
    if (!action || *action < 0xf3 || *action > 0xfa || !slot || !callback_lo || !callback_hi
        || !byte(0x6e92)) return std::nullopt;
    const unsigned index = *action - 0xf3U;
    const bool load = index < 4;
    const auto callback = static_cast<std::uint16_t>(*callback_lo | (static_cast<unsigned>(*callback_hi) << 8U));
    if (*slot != index % 4U + 1U || callback != (load ? 0x7519 : 0x7511)) return std::nullopt;

    // The selected record must belong to one of the active hit-test lists.
    const unsigned record = 0x321fU + index * 8U;
    bool active = false;
    for (const auto& [pointer_at, count_at] : {std::pair{0x75a6U, 0x75a8U}, {0x75acU, 0x75aeU}}) {
        const auto lo = byte(pointer_at), hi = byte(pointer_at + 1U), count = byte(count_at);
        if (!lo || !hi || !count || *count > 32) continue;
        const unsigned base = *lo | (static_cast<unsigned>(*hi) << 8U);
        if (record >= base && (record - base) % 8U == 0 && (record - base) / 8U < *count)
            active = true;
    }
    if (!active) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-file-callback-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x6e92},
          MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
          static_cast<std::uint32_t>(load ? 1 : 0)}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    return MillenniumDosFileAccessCallback{*slot, load, 0xc958};
}

} // namespace eon
