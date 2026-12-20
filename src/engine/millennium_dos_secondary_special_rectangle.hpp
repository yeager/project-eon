#pragma once

#include "engine/millennium_dos_secondary_special_render.hpp"
#include "engine/millennium_dos_f4_ega_rectangle.hpp"

namespace eon {

// $4d3a selects descriptor $0e at $4a2a. Its zero pattern skips
// $4e4f, and $4e17 expands the rectangle by four pixels on each side.
[[nodiscard]] inline MillenniumDosF4EgaRectangle draw_millennium_dos_secondary_special_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::span<const std::uint8_t> text, std::uint16_t text_segment,
    std::span<const std::uint8_t> video, std::uint16_t video_segment) {
    MillenniumDosF4EgaRectangle out;
    out.error = "Secondary special rectangle caller or media differs";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned || !sequence.map_navigation
        || !sequence.secondary_special_active || sequence.original_execution_observed
        || sequence.next_instruction != 0x4d33 || sequence.next_target || sequence.ax != 0x0e
        || !text_segment || !video_segment || !vga.function_zero_complete || vga.original_bios_observed
        || vga.generation != sequence.generation || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text.size() != 2040 || to_hex(sha256(text))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) {
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = sequence.game_segment;
    out.error = "Secondary special rectangle game code differs";
    for (const auto& [start, count] : {std::pair{0x830fU, 0x0dU}, {0x4a2aU, 12U}, {0x4d2cU, 0x40U},
             {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    constexpr std::array<std::uint16_t, 6> row{94, 80, 52, 160, 12, 0};
    out.error = "Secondary special rectangle descriptor or vector differs";
    for (unsigned i = 0; i < row.size(); ++i) if (word(cs, 0x4a2aU + 2U * i) != row[i]) return out;
    if (word(cs, 0x4d28) != 7 || word(cs, 0x4d2a) != 15 || byte(cs, 0xda05) != 4
        || byte(cs, 0x07d8) != 0 || word(0, 0x024c) != 0 || word(0, 0x024e) != text_segment
        || word(0, 0x0244) != 0 || word(0, 0x0246) != video_segment) return out;
    out.error = "Secondary special rectangle video code differs";
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i) if (byte(video_segment, start + i) != video[start + i]) return out;
    out.error = "Secondary special rectangle text driver differs";
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)), text_segment, text_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        if (handler + 17U > text.size()) return out;
        for (unsigned i = 0; i < 17; ++i) if (byte(text_segment, handler + i) != text[handler + i]) return out;
        const auto colour = session.observe_call({1, text_segment, handler, 5, 12, 0, 0});
        out.effects = {"millennium-secondary-special-rectangle-" + std::to_string(sequence.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, width, value);
        };
        using W = MemoryTransferElementWidth;
        dos(0x011f, W::byte, 12);
        for (const auto& w : colour.writes)
            put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? W::byte : W::word, w.value);
        for (const auto& [at, value] : {std::pair{0x4d20U, 90U}, {0x4d22U, 76U}, {0x4d24U, 60U}, {0x4d26U, 168U}})
            dos(at, W::word, static_cast<std::uint16_t>(value));
        for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
            dos(at, W::byte, static_cast<std::uint16_t>(value));
        put({NativeRuntimeAddressSpace::dos_segmented, video_segment, 0x008d}, W::byte, 0);
        for (unsigned p = 0; p < 4; ++p) for (unsigned y = 90; y < 150; ++y) for (unsigned x = 19; x < 61; ++x)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), y * 80U + x},
                W::byte, p < 3 ? 255 : 0);
        out.next_instruction = 0x8318; out.accepted = true; out.error.clear();
    } catch (const std::exception& e) { out.effects = {}; out.error = e.what(); }
    return out;
}

} // namespace eon
