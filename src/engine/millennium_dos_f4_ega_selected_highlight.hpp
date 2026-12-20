#pragma once

#include "engine/millennium_dos_f4_selected_record.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/millennium_dos_video_driver.hpp"

namespace eon {

struct MillenniumDosF4EgaSelectedHighlight {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0;
};

// $4d36($1c) uses the same $4e17 driver passes as the F4 window.
// Only the aligned, source-proven record is admitted. Cursor hiding and
// the VGA port commits remain separate obligations.
[[nodiscard]] inline MillenniumDosF4EgaSelectedHighlight draw_millennium_dos_f4_ega_selected_highlight(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t segment,
    std::span<const std::uint8_t> text, std::uint16_t text_segment,
    std::span<const std::uint8_t> video, std::uint16_t video_segment) {
    MillenniumDosF4EgaSelectedHighlight out;
    out.error = "F4 selected highlight requires owned EGA drivers and rectangle";
    const auto rectangle = millennium_dos_f4_selection_rectangle(game, memory, segment, 0xba98, 0x4d36);
    if (!rectangle || !text_segment || !video_segment || !vga.function_zero_complete
        || vga.current_mode != 0x0e || vga.original_bios_observed
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || text.size() != 2040 || to_hex(sha256(text)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video.size() != 4632 || to_hex(sha256(video)) != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x13aU;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(segment, at); };
    if (byte(0x4d28) != 7 || byte(0x4d29) != 0 || byte(0x4d2a) != 15 || byte(0x4d2b) != 0
        || memory.read_dos_owned_byte(0, 0x024c) != 0 || memory.read_dos_owned_byte(0, 0x024d) != 0
        || memory.read_dos_owned_byte(0, 0x024e) != static_cast<std::uint8_t>(text_segment)
        || memory.read_dos_owned_byte(0, 0x024f) != static_cast<std::uint8_t>(text_segment >> 8U)
        || memory.read_dos_owned_byte(0, 0x0244) != 0 || memory.read_dos_owned_byte(0, 0x0245) != 0
        || memory.read_dos_owned_byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || memory.read_dos_owned_byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U)) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(video_segment, static_cast<std::uint16_t>(start + i)) != video[start + i]) return out;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)), text_segment, text_segment, 0});
        for (unsigned ah : {4U, 5U}) {
            const auto handler = session.profile().handler_offsets[ah];
            for (unsigned i = 0; i < 17 && handler + i < text.size(); ++i)
                if (memory.read_dos_owned_byte(text_segment, static_cast<std::uint16_t>(handler + i)) != text[handler + i]) return out;
        }
        const auto foreground = session.observe_call({1, text_segment, session.profile().handler_offsets[5], 5, 15, 0, 0, 0});
        const auto background = session.observe_call({2, text_segment, session.profile().handler_offsets[4], 4, 0, 0, 0, 0});
        out.effects = {"millennium-f4-selected-highlight-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, segment, at}, width, value);
        };
        for (const auto& call : {foreground, background}) for (const auto& write : call.writes)
            put({NativeRuntimeAddressSpace::dos_segmented, write.segment, write.offset},
                write.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, write.value);
        for (const auto& [at, value] : {std::pair{0x4d20U, 36U}, {0x4d22U, 92U}, {0x4d24U, 152U}, {0x4d26U, 208U}})
            dos(static_cast<std::uint16_t>(at), MemoryTransferElementWidth::word, static_cast<std::uint16_t>(value));
        for (const auto& [at, value] : {std::pair{0x011fU, 15U}, {0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}})
            dos(static_cast<std::uint16_t>(at), MemoryTransferElementWidth::byte, static_cast<std::uint16_t>(value));
        put({NativeRuntimeAddressSpace::dos_segmented, video_segment, 0x008d}, MemoryTransferElementWidth::byte, 0);
        // The aligned $07 pass overwrites $0c with scratch colour 7.
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned y = 36; y < 188; ++y) for (unsigned x = 23; x < 75; ++x)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                    MemoryTransferElementWidth::byte, plane < 3 ? 255 : 0);
        out.next_instruction = 0x4d6a; out.accepted = true; out.error.clear();
    } catch (const std::exception&) { out.effects = {}; }
    return out;
}

} // namespace eon
