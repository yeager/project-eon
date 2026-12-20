#pragma once

#include "engine/millennium_dos_file_access_dispatch.hpp"

namespace eon {

// The service supplying this result must have completed the requested DOS
// call. Carry and AX are the actual returned values for that call.
struct MillenniumDosFileAccessDosReturn {
    std::uint16_t wrapper = 0, ax = 0;
    bool carry = false;
};
struct MillenniumDosFileAccessContinuation {
    std::uint16_t instruction = 0, handle_or_error = 0;
    bool carry = false;
};

// $053a/$0557 store AX at CS:$da00 even on failure. The caller tests
// carry at $c6e5/$c7f5. This models that return only, with no DOS I/O.
[[nodiscard]] inline std::optional<MillenniumDosFileAccessContinuation>
complete_millennium_dos_file_access(
    NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game,
    const MillenniumDosFileAccessRequest& request, MillenniumDosFileAccessDosReturn result) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const bool load = request.operation == MillenniumDosFileAccessOperation::open_load;
    if ((!load && request.operation != MillenniumDosFileAccessOperation::create_save)
        || request.slot < 1 || request.slot > 4
        || request.filename_offset != 0xc60cU + (request.slot - 1U) * 13U
        || request.caller_return != 0xc974 || request.dos_wrapper != (load ? 0x53a : 0x557)
        || request.wrapper_return != (load ? 0xc7f5 : 0xc6e5)
        || result.wrapper != request.dos_wrapper) return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, size] : {std::pair{0x53aU, 0x6dU}, {0xc6d5U, 0x15U},
            {0xc7e5U, 0x15U}, {0xc60cU, 0x34U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return std::nullopt;
    const auto lo = byte(0xc640), hi = byte(0xc641);
    if (!lo || !hi || static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U)) != request.filename_offset
        || byte(0xda13) != request.slot || byte(0x6e92) != (load ? 1 : 0)
        || !byte(0xda00) || !byte(0xda01)) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-file-dos-return-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda00},
          MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, result.ax}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    const auto next = static_cast<std::uint16_t>(result.carry ? (load ? 0xc657 : 0xc652)
                                                            : (load ? 0xc7fa : 0xc6ea));
    return MillenniumDosFileAccessContinuation{next, result.ax, result.carry};
}

} // namespace eon
