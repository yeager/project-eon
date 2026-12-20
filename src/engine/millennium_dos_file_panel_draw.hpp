#pragma once

#include "engine/millennium_dos_file_panel_outline.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include <string>

namespace eon {

struct MillenniumDosFilePanelDraw {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    unsigned ega_graphics_controller_writes = 0;
    std::uint16_t return_instruction = 0;
    std::string error;
};

// $4e17 follows the row-$22 $4e4f mouse service. The aligned $0c pass
// is overwritten by the $07 fill; only the final planar pixels are exposed.
[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_file_panel(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosFilePanelGeometry& geometry, std::span<const std::uint8_t> video,
    std::uint16_t video_segment) {
    MillenniumDosFilePanelDraw out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x7415 || prior.si != 0x4b1a || prior.ax != 15
        || prior.next_instruction != 0x4d5f || prior.next_target != 0x4e17
        || !geometry.accepted || geometry.return_instruction != 0x4d5f || geometry.resume_target != 0x4e17
        || geometry.mouse_requests[0] != std::array<std::uint16_t, 3>{8, 38, 100}
        || geometry.mouse_requests[1] != std::array<std::uint16_t, 3>{7, 16, 616}
        || !video_segment || !vga.function_zero_complete || vga.original_bios_observed
        || vga.generation != prior.generation || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0x4e17U, 0x38U}, {0x04d8U, 0x17U},
             {0x0498U, 0x20U}, {0x0124U, 13U}, {0x4b1aU, 12U}, {0x4d09U, 0x17U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (word(cs, 0x4d28) != 7 || word(cs, 0x4d2a) != 15
        || word(cs, 0x07e2) != 16 || word(cs, 0x07e4) != 616
        || word(cs, 0x07e6) != 38 || word(cs, 0x07e8) != 100
        || byte(cs, 0xda05) != 4 || byte(cs, 0x07d8) != 0 || byte(cs, 0x07d9) != 1
        || word(0, 0x0244) != 0 || word(0, 0x0246) != video_segment) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(video_segment, start + i) != video[start + i]) return out;
    try { static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return out; }
    out.effects = {"millennium-file-panel-draw-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, value);
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [at, value] : {std::pair{0x4d20U, 34U}, {0x4d22U, 4U}, {0x4d24U, 76U}, {0x4d26U, 312U}})
        dos(cs, at, W::word, static_cast<std::uint16_t>(value));
    for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
        dos(cs, at, W::byte, static_cast<std::uint16_t>(value));
    dos(video_segment, 0x008d, W::byte, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 34; y < 110; ++y) for (unsigned x = 1; x < 79; ++x)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                W::byte, plane < 3 ? 255 : 0);
    out.ega_graphics_controller_writes = 17U + 6U * 76U;
    out.return_instruction = 0x7428;
    out.accepted = true;
    return out;
}

} // namespace eon
