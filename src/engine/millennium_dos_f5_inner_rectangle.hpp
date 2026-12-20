#pragma once

#include "engine/millennium_dos_f4_ega_rectangle.hpp"
#include "engine/millennium_dos_f5_bulletin_screen_save.hpp"

namespace eon {

// $beca calls $4d2c with AX=$14. Its EGA rectangle uses row $4a72,
// which differs from the outer bulletin's $4a7e row. The caller must commit
// the same $4e17 port sequence as the outer bulletin separately.
[[nodiscard]] inline MillenniumDosF4EgaRectangle draw_millennium_dos_f5_inner_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::span<const std::uint8_t> text_driver, std::uint16_t text_segment,
    std::span<const std::uint8_t> video_driver, std::uint16_t video_segment,
    const MillenniumDosF4EgaScreenSave& save) {
    MillenniumDosF4EgaRectangle out;
    out.error = "Inner bulletin rectangle requires the owned $beca caller and EGA save";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned
        || sequence.original_execution_observed || !sequence.map_navigation || !sequence.map_function_five
        || sequence.next_instruction != 0xbeca || sequence.next_target != 0x4d2c || sequence.ax != 0x14
        || !save.accepted || save.next_instruction != 0x4d33 || !text_segment || !video_segment
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text_driver.size() != 2040 || to_hex(sha256(text_driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video_driver.size() != 4632 || to_hex(sha256(video_driver)) != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xbec7U, 6U}, {0x4a72U, 12U}, {0x4d2cU, 0x40U},
             {0x4e17U, 0x38U}, {0x4e4fU, 0x27U}, {0x06cfU, 0x0cU}, {0x0131U, 13U},
             {0x0b1bU, 0x10U}, {0x0b2bU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(video_segment, static_cast<std::uint16_t>(start + i))
                != video_driver[start + i]) return out;
    if (word(0x4a72) != 40 || word(0x4a74) != 8 || word(0x4a76) != 106 || word(0x4a78) != 304
        || word(0x4a7a) != 15 || word(0x4a7c) != 0 || word(0x4d28) != 7 || word(0x4d2a) != 15
        || byte(0xda05) != 4 || byte(0x07d8) != 0 || byte(0x07d9) != 1 || word(0x0107) != 0xa000
        || memory.read_dos_owned_byte(0, 0x024c) != 0 || memory.read_dos_owned_byte(0, 0x024d) != 0
        || memory.read_dos_owned_byte(0, 0x024e) != static_cast<std::uint8_t>(text_segment)
        || memory.read_dos_owned_byte(0, 0x024f) != static_cast<std::uint8_t>(text_segment >> 8U)
        || memory.read_dos_owned_byte(0, 0x0244) != 0 || memory.read_dos_owned_byte(0, 0x0245) != 0
        || memory.read_dos_owned_byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || memory.read_dos_owned_byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U)) return out;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video_driver, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text_driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text_driver)), text_segment, text_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        if (handler + 17U > text_driver.size()) return out;
        for (unsigned i = 0; i < 17; ++i)
            if (memory.read_dos_owned_byte(text_segment, static_cast<std::uint16_t>(handler + i))
                != text_driver[handler + i]) return out;
        const auto colour = session.observe_call({1, text_segment, handler, 5, 15, 0, 0, 0});
        out.effects = {"millennium-f5-inner-rectangle-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, sequence.game_segment, at}, width, value);
        };
        using W = MemoryTransferElementWidth;
        dos(0x011f, W::byte, 15);
        for (const auto& w : colour.writes)
            put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? W::byte : W::word, w.value);
        for (const auto& [at, value] : {std::pair{0x4d20U, 36U}, {0x4d22U, 4U}, {0x4d24U, 114U}, {0x4d26U, 312U}})
            dos(static_cast<std::uint16_t>(at), W::word, static_cast<std::uint16_t>(value));
        for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
            dos(static_cast<std::uint16_t>(at), W::byte, static_cast<std::uint16_t>(value));
        put({NativeRuntimeAddressSpace::dos_segmented, video_segment, 0x008d}, W::byte, 0);
        for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 36; y < 150; ++y)
            for (unsigned x = 1; x < 79; ++x)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                    W::byte, plane < 3 ? 255 : 0);
        out.next_instruction = 0x4d6a;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception&) { out.effects = {}; return out; }
}

} // namespace eon
