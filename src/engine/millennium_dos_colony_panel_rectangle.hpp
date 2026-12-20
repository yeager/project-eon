#pragma once

#include "engine/millennium_dos_file_panel_draw.hpp"

namespace eon {

// $71f2 calls $4d36 with row $19. Unlike the preceding $4d2c,
// this call skips the screen copy and applies the row's mouse bounds.
[[nodiscard]] inline MillenniumDosFilePanelDraw draw_millennium_dos_colony_body_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> video, std::uint16_t video_segment) {
    MillenniumDosFilePanelDraw out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x71ca || prior.ax != 0x19
        || prior.next_instruction != 0x71f5 || prior.next_target != 0x4d36 || !video_segment
        || vga.generation != prior.generation || !vga.function_zero_complete || vga.original_bios_observed
        || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) {
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0x71f2U, 3U}, {0x4d36U, 0x35U},
             {0x4e17U, 0x38U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U},
             {0x0bd7U, 8U}, {0x4aaeU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (byte(cs, 0x07d8) != 0 || byte(cs, 0xda05) != 4 || byte(cs, 0x011f) != 15
        || byte(0, 0x0244) != 0 || byte(0, 0x0245) != 0
        || byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U)) return out;
    constexpr unsigned required = 1U << 5U;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || (vga.ega_mode_graphics_controller_registers[5] & 3U)) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(video_segment, start + i) != video[start + i]) return out;
    try { static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return out; }
    out.effects = {"millennium-colony-body-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](NativeRuntimeLocation at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dos = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, value);
    };
    for (const auto& [at, value] : {std::pair{0x4d20U, 52U}, {0x4d22U, 20U}, {0x4d24U, 90U}, {0x4d26U, 224U},
             {0x07e6U, 56U}, {0x07e8U, 132U}, {0x07e2U, 48U}, {0x07e4U, 456U}})
        dos(cs, at, W::word, static_cast<std::uint16_t>(value));
    for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
        dos(cs, at, W::byte, static_cast<std::uint16_t>(value));
    dos(video_segment, 0x008d, W::byte, 0);
    for (unsigned p = 0; p < 4; ++p) for (unsigned y = 52; y < 142; ++y)
        for (unsigned x = 5; x < 59; ++x)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), y * 80U + x},
                W::byte, p < 3 ? 255 : 0);
    out.ega_graphics_controller_writes = 17U + 6U * 90U;
    out.return_instruction = 0x71f5;
    out.accepted = true;
    return out;
}

} // namespace eon
