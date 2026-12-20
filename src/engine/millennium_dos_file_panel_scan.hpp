#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosFilePanelScanRequest {
    std::uint16_t instruction = 0, target = 0, dx = 0, cx = 0;
    std::uint8_t slot = 0;
};

// After the $c9a9 colour call, $c9b9 passes the first of four
// 13-byte filenames to the DOS open wrapper. No filesystem access occurs.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelScanRequest>
begin_millennium_dos_file_panel_scan(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t returned_call,
    std::uint16_t returned_target, std::uint16_t returned_to) {
    if (!cs || returned_call != 0xc9a9 || returned_target != 0x06cf || returned_to != 0xc9ac
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (const auto& [start, count] : {std::pair{0xc9a7U, 0x1cU}, {0x053aU, 0x20U}, {0xc60cU, 0x34U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    if (memory.read_dos_owned_byte(cs, 0x011f) != 7) return std::nullopt;
    for (unsigned slot = 0; slot < 4; ++slot)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc618U + slot * 13U)) != 0)
            return std::nullopt;
    return MillenniumDosFilePanelScanRequest{0xc9bb, 0x053a, 0xc60c, 4, 1};
}

// The open wrapper stores AX even on failure. A successful open requests
// a 26-byte header read; failure skips directly to the slot result store.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelScanRequest>
complete_millennium_dos_file_panel_scan_open(NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, const MillenniumDosFilePanelScanRequest& request,
    std::uint16_t ax, bool carry) {
    if (!cs || request.instruction != 0xc9bb || request.target != 0x053a
        || request.slot < 1 || request.slot > 4 || request.cx != 5U - request.slot
        || request.dx != 0xc60cU + (request.slot - 1U) * 13U
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (const auto& [start, count] : {std::pair{0xc9b5U, 0x18U}, {0x053aU, 0x20U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    if (!memory.read_dos_owned_byte(cs, 0xda00) || !memory.read_dos_owned_byte(cs, 0xda01))
        return std::nullopt;
    NativeRuntimeEffectBatch effects{"file-panel-scan-open-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda00}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, ax}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    if (carry) return MillenniumDosFilePanelScanRequest{0xc9d9, 0, 0, 0, request.slot};
    return MillenniumDosFilePanelScanRequest{0xc9c9, 0x0574, 0xc56c, 0x1a, request.slot};
}

} // namespace eon
