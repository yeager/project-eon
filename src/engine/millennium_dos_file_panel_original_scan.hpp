#pragma once

#include "engine/millennium_dos_file_panel_scan.hpp"
#include "engine/millennium_dos_save_session.hpp"

namespace eon {

struct MillenniumDosFilePanelOriginalHeaderRead {
    std::uint16_t instruction = 0xc9d5;
    std::uint16_t si = 0xc582;
    std::uint16_t virtual_closed_handle = 0;
};

// A scoped read-only virtual handle for the one authenticated DOS save
// supplied with the English release. Other filenames remain host boundaries.
// The handle is allocated by the caller and never refers to an OS descriptor.
// Stop before LODSW: the original game has not established DF at this boundary.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelOriginalHeaderRead>
read_millennium_dos_original_first_slot_header(const MillenniumDosSaveSession& save,
    NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game,
    const MillenniumDosFilePanelScanRequest& request, std::uint16_t virtual_handle) {
    if (!virtual_handle || !cs || request.instruction != 0xc9bb
        || request.target != 0x053a || request.dx != 0xc60c || request.cx != 4 || request.slot != 1
        || save.sha256() != "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7"
        || save.serialized_bytes().size() != MillenniumDosSaveLayout::serialized_size
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xc9b5U, 0x33U}, {0x0574U, 0x22U}, {0x0596U, 0x14U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return std::nullopt;
    constexpr char filename[] = "2200SAVE.I  ";
    for (unsigned i = 0; i < sizeof(filename); ++i)
        if (byte(0xc60cU + i) != static_cast<std::uint8_t>(filename[i])) return std::nullopt;
    for (unsigned at = 0xc56c; at < 0xc56c + 26U; ++at) if (!byte(at)) return std::nullopt;
    auto staged = memory;
    if (!complete_millennium_dos_file_panel_scan_open(staged, cs, game, request, virtual_handle, false))
        return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-file-panel-original-header-" + std::to_string(staged.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto bytes = save.serialized_bytes();
    for (unsigned i = 0; i < 26; ++i) put(0xc56cU + i, bytes[i]);
    if (!staged.apply(effects).accepted) return std::nullopt;
    memory = std::move(staged);
    return MillenniumDosFilePanelOriginalHeaderRead{0xc9d5, 0xc582, virtual_handle};
}

// The caller must independently establish DF before executing LODSW and STOSW.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelScanRequest>
resume_millennium_dos_original_first_slot_header(NativeRuntimeMemory& memory,
    std::uint16_t cs, const MillenniumDosFilePanelOriginalHeaderRead& read,
    bool direction_flag_clear) {
    if (!direction_flag_clear || !cs || !read.virtual_closed_handle
        || read.instruction != 0xc9d5 || read.si != 0xc582
        || memory.read_dos_owned_byte(cs, 0xda00) != (read.virtual_closed_handle & 0xffU)
        || memory.read_dos_owned_byte(cs, 0xda01) != (read.virtual_closed_handle >> 8U)) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-file-panel-original-slot-" + std::to_string(memory.revision()), true, {}};
    for (unsigned i = 0; i < 4; ++i) {
        if (!memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc642U + i))) return std::nullopt;
        const auto value = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc582U + i));
        if (!value) return std::nullopt;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0xc642U + i}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, *value});
    }
    if (!memory.apply(effects).accepted) return std::nullopt;
    return MillenniumDosFilePanelScanRequest{0xc9bb, 0x053a, 0xc619, 3, 2};
}

[[nodiscard]] inline std::optional<MillenniumDosFilePanelScanRequest>
scan_millennium_dos_original_first_slot(const MillenniumDosSaveSession& save,
    NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game,
    const MillenniumDosFilePanelScanRequest& request, std::uint16_t virtual_handle,
    bool direction_flag_clear) {
    if (!direction_flag_clear) return std::nullopt;
    auto staged = memory;
    const auto read = read_millennium_dos_original_first_slot_header(save, staged, cs, game, request, virtual_handle);
    if (!read) return std::nullopt;
    const auto next = resume_millennium_dos_original_first_slot_header(staged, cs, *read, true);
    if (!next) return std::nullopt;
    memory = std::move(staged);
    return next;
}

} // namespace eon
