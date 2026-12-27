#pragma once

#include "engine/millennium_dos_f4_ega_screen_save.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "data/millennium_dos_video_driver.hpp"

namespace eon {

struct MillenniumDosF4EgaRectangle {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    // The host must also commit the driver's EGA port sequence.
    bool requires_vga_port_commit = true;
    std::uint16_t next_instruction = 0;
};

// Final visible result of the aligned EGA $4d2c/$4e17 rectangle only.
// The preceding $4b70 save and VGA/mouse state are separate obligations.
[[nodiscard]] inline MillenniumDosF4EgaRectangle draw_millennium_dos_f4_ega_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t segment,
    std::span<const std::uint8_t> text_driver, std::uint16_t text_segment,
    std::span<const std::uint8_t> video_driver, std::uint16_t video_segment,
    const MillenniumDosF4EgaScreenSave& save) {
    MillenniumDosF4EgaRectangle out;
    out.error = "F4 EGA rectangle requires the saved screen and owned driver";
    if (!save.accepted || save.next_instruction != 0x4d33 || !segment || !text_segment || !video_segment
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text_driver.size() != 2040 || to_hex(sha256(text_driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video_driver.size() != 4632 || to_hex(sha256(video_driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const bool queue_head = save.queue_panel && !save.queue_body;
    const bool queue_body = save.queue_panel && save.queue_body;
    const unsigned row = queue_head ? 0x4a8aU : queue_body ? 0x4a96U : save.colony_panel ? 0x4aa2U : save.industry_panel ? 0x4adeU : save.bulletin_panel ? 0x4a7eU : 0x49beU;
    if (queue_body)
        for (unsigned i = 0; i < 6; ++i)
            if (byte(static_cast<std::uint16_t>(0x6fd7U + i)) != game[0x6ed7U + i]) return out;
    for (const auto& [start, count] : {std::pair{row, 12U}, {0x4d2cU, 0x40U},
             {0x4e17U, 0x38U}, {0x4e4fU, 0x27U}, {0x06cfU, 0x0cU}, {0x0131U, 13U},
             {0x0b1bU, 0x10U}, {0x0b2bU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                return out;
    if (word(static_cast<std::uint16_t>(row)) != (queue_head ? 40 : queue_body ? 64 : save.colony_panel ? 40 : save.industry_panel ? 44 : save.bulletin_panel ? 40 : 52)
        || word(static_cast<std::uint16_t>(row + 2U)) != (save.queue_panel ? 8 : save.colony_panel ? 24 : save.industry_panel ? 136 : save.bulletin_panel ? 8 : 32)
        || word(static_cast<std::uint16_t>(row + 4U)) != (queue_head ? 16 : queue_body ? 106 : save.colony_panel ? 8 : save.industry_panel ? 68 : save.bulletin_panel ? 82 : 120)
        || word(static_cast<std::uint16_t>(row + 6U)) != (save.queue_panel ? 304 : save.colony_panel ? 208 : save.industry_panel ? 168 : save.bulletin_panel ? 304 : 256)
        || word(static_cast<std::uint16_t>(row + 8U)) != (queue_head || save.colony_panel ? 15 : 0)
        || word(static_cast<std::uint16_t>(row + 10U)) != (queue_body ? 1 : save.queue_panel || save.bulletin_panel || save.industry_panel || save.colony_panel ? 0 : 1)
        || word(0x4d28) != 7 || word(0x4d2a) != 15 || byte(0xda05) != 4
        || byte(0x07d8) != 0 || byte(0x07d9) != 1 || word(0x0107) != 0xa000
        || memory.read_dos_owned_byte(0, 0x024c) != 0
        || memory.read_dos_owned_byte(0, 0x024d) != 0
        || memory.read_dos_owned_byte(0, 0x024e) != static_cast<std::uint8_t>(text_segment)
        || memory.read_dos_owned_byte(0, 0x024f) != static_cast<std::uint8_t>(text_segment >> 8U)
        || memory.read_dos_owned_byte(0, 0x0244) != 0
        || memory.read_dos_owned_byte(0, 0x0245) != 0
        || memory.read_dos_owned_byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || memory.read_dos_owned_byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U))
        return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U},
             {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(video_segment, static_cast<std::uint16_t>(start + i))
                != video_driver[start + i]) return out;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video_driver, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text_driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text_driver)), text_segment, text_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        for (unsigned i = 0; i < 17 && handler + i < text_driver.size(); ++i)
            if (memory.read_dos_owned_byte(text_segment, static_cast<std::uint16_t>(handler + i))
                != text_driver[handler + i]) return out;
        const auto colour = session.observe_call({1, text_segment, handler, 5,
            static_cast<std::uint8_t>(queue_head || save.colony_panel ? 15 : 0), 0, 0, 0});
        out.effects = {"millennium-dos-f4-ega-rectangle-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, segment, at}, width, value);
        };
        dos(0x011f, MemoryTransferElementWidth::byte, queue_head || save.colony_panel ? 15 : 0);
        for (const auto& write : colour.writes)
            put({NativeRuntimeAddressSpace::dos_segmented, write.segment, write.offset},
                write.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                write.value);
        // $4e4f sets vertical and doubled horizontal mouse limits.
        // The bulletin's zero pattern skips $4e4f and its mouse-limit writes.
        if (queue_body)
            for (const auto& [at, value] : {std::pair{0x07e6U, 64U}, {0x07e8U, 164U},
                     {0x07e2U, 16U}, {0x07e4U, 616U}})
                dos(static_cast<std::uint16_t>(at), MemoryTransferElementWidth::word,
                    static_cast<std::uint16_t>(value));
        if (!save.queue_panel && !save.bulletin_panel && !save.industry_panel && !save.colony_panel)
            for (const auto& [at, value] : {std::pair{0x07e6U, 52U}, {0x07e8U, 166U},
                     {0x07e2U, 64U}, {0x07e4U, 568U}})
                dos(static_cast<std::uint16_t>(at), MemoryTransferElementWidth::word,
                    static_cast<std::uint16_t>(value));
        for (const auto& [at, value] : {std::pair{0x4d20U, queue_head ? 36U : queue_body ? 60U : save.colony_panel ? 36U : save.industry_panel ? 40U : save.bulletin_panel ? 36U : 48U},
                 {0x4d22U, save.queue_panel ? 4U : save.colony_panel ? 20U : save.industry_panel ? 132U : save.bulletin_panel ? 4U : 28U},
                 {0x4d24U, queue_head ? 24U : queue_body ? 114U : save.colony_panel ? 16U : save.industry_panel ? 76U : save.bulletin_panel ? 90U : 128U},
                 {0x4d26U, save.queue_panel ? 312U : save.colony_panel ? 224U : save.industry_panel ? 176U : save.bulletin_panel ? 312U : 264U}})
            dos(static_cast<std::uint16_t>(at), MemoryTransferElementWidth::word,
                static_cast<std::uint16_t>(value));
        for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
            dos(static_cast<std::uint16_t>(at), MemoryTransferElementWidth::byte,
                static_cast<std::uint16_t>(value));
        put({NativeRuntimeAddressSpace::dos_segmented, video_segment, 0x008d},
            MemoryTransferElementWidth::byte, 0);
        // $07 fills the aligned rectangle. Scratch colour is 7.
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned y = queue_head ? 36U : queue_body ? 60U : save.colony_panel ? 36U : save.industry_panel ? 40U : save.bulletin_panel ? 36U : 48U;
                 y < (queue_head ? 60U : queue_body ? 174U : save.colony_panel ? 52U : save.industry_panel ? 116U : save.bulletin_panel ? 126U : 176U); ++y)
                for (unsigned x = save.queue_panel ? 1U : save.colony_panel ? 5U : save.industry_panel ? 33U : save.bulletin_panel ? 1U : 7U;
                     x < (save.queue_panel ? 79U : save.colony_panel ? 59U : save.industry_panel ? 77U : save.bulletin_panel ? 79U : 73U); ++x)
                    put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                        y * 80U + x}, MemoryTransferElementWidth::byte, plane < 3 ? 255 : 0);
        out.next_instruction = save.queue_panel ? (queue_head ? 0x6fd7 : 0x6fdd) : 0x4d6a;
        out.accepted = true;
        out.error.clear();
    } catch (const std::exception&) {
        out.effects = {};
    }
    return out;
}

} // namespace eon
