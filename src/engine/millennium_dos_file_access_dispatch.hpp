#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

enum class MillenniumDosFileAccessOperation { create_save, open_load };
struct MillenniumDosFileAccessRequest {
    MillenniumDosFileAccessOperation operation;
    std::uint8_t slot;
    std::uint16_t filename_offset, caller_return, dos_wrapper, wrapper_return;
};

// Model the slot selection after $c958's display call returned, through
// the filename setup in $c6d5 or $c7e5. This requests no filesystem I/O.
[[nodiscard]] inline std::optional<MillenniumDosFileAccessRequest>
dispatch_millennium_dos_file_access_slot(NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, bool display_call_returned) {
    if (!display_call_returned || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, size] : {std::pair{0xc958U, 0x1cU}, {0xc6d5U, 0x15U},
            {0xc7e5U, 0x15U}, {0xc60cU, 0x34U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return std::nullopt;
    const auto slot = byte(0xda13), mode = byte(0x6e92);
    if (!slot || *slot < 1 || *slot > 4 || !mode || *mode > 1
        || !byte(0xc640) || !byte(0xc641)) return std::nullopt;
    const auto filename = static_cast<std::uint16_t>(0xc60cU + (*slot - 1U) * 13U);
    const bool load = *mode != 0;
    NativeRuntimeEffectBatch effects{"millennium-file-slot-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xc640},
          MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, filename}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    return MillenniumDosFileAccessRequest{
        load ? MillenniumDosFileAccessOperation::open_load : MillenniumDosFileAccessOperation::create_save,
        *slot, filename, 0xc974, static_cast<std::uint16_t>(load ? 0x53a : 0x557),
        static_cast<std::uint16_t>(load ? 0xc7f5 : 0xc6e5)};
}

} // namespace eon
