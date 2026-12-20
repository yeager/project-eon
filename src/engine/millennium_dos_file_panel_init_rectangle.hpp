#pragma once

#include "engine/millennium_dos_file_panel_draw.hpp"

namespace eon {

namespace detail {
// The two $4d36 calls in $c980 use unflagged rows, so no $4e4f
// mouse-limit calls occur. The host must first service $06cf with colour 7.
[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_file_panel_init_rectangle_owned(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> video, std::uint16_t video_segment, bool caller_owned) {
    MillenniumDosFilePanelDraw out;
    const bool first = prior.next_instruction == 0xc989 && prior.ax == 0x23;
    const bool second = prior.next_instruction == 0xc98f && prior.ax == 0x27;
    if ((!first && !second) || prior.next_target != 0x4d36 || !prior.generation || !prior.game_segment
        || !prior.eon_owned || prior.original_execution_observed || !prior.map_navigation || !caller_owned
        || !video_segment || !vga.function_zero_complete || vga.original_bios_observed
        || vga.generation != prior.generation || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 1U << 5U;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || (gc[5] & 3U)) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto cs = prior.game_segment;
    const unsigned row = first ? 0x4b26U : 0x4b56U;
    for (const auto& [start, count] : {std::pair{0xc980U, 0x18U}, {0x4d36U, 0x35U},
             {0x4e17U, 0x38U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U},
             {0x0bd7U, 8U}, {row, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (byte(cs, 0x07d8) != 0 || byte(cs, 0xda05) != 4 || byte(cs, 0x011f) != 7
        || byte(0, 0x0244) != 0 || byte(0, 0x0245) != 0
        || byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U)) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(video_segment, start + i) != video[start + i]) return out;
    try { static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return out; }
    out.effects = {"millennium-file-panel-init-rectangle-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [at, value] : {std::pair{0x4d20U, 52U}, {0x4d22U, first ? 20U : 172U},
             {0x4d24U, 48U}, {0x4d26U, 128U}})
        put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, W::word, static_cast<std::uint16_t>(value));
    for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
        put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, W::byte, static_cast<std::uint16_t>(value));
    put({NativeRuntimeAddressSpace::dos_segmented, video_segment, 0x008d}, W::byte, 0);
    const unsigned left = first ? 5 : 43;
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 52; y < 100; ++y) for (unsigned x = left; x < left + 32; ++x)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                W::byte, plane < 3 ? 255 : 0);
    out.ega_graphics_controller_writes = 17U + 6U * 48U;
    out.return_instruction = first ? 0xc98c : 0xc992;
    out.accepted = true;
    return out;
}

} // namespace detail

[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_file_panel_init_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> video, std::uint16_t video_segment) {
    return detail::draw_millennium_dos_file_panel_init_rectangle_owned(
        game, memory, vga, prior, video, video_segment, prior.cx == 0x7415);
}

} // namespace eon
