#pragma once

#include "engine/millennium_dos_f4_ega_rectangle.hpp"
#include "engine/millennium_dos_research_panel_coordinator.hpp"

namespace eon {

// $4d2c($13) saves the screen before drawing table row $13.
// $4c89($07) draws its table row without saving the screen.
[[nodiscard]] inline MillenniumDosF4EgaRectangle draw_millennium_dos_research_panel_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosResearchPanelCheckpoint& panel,
    std::span<const std::uint8_t> text, std::uint16_t ts,
    std::span<const std::uint8_t> video, std::uint16_t vs,
    const MillenniumDosF4EgaScreenSave* save = nullptr) {
    MillenniumDosF4EgaRectangle out;
    out.error = "Research panel rectangle requires owned source and EGA state";
    const auto& q = panel.request;
    const bool screen = q.target == 0x4d2c && q.argument == 0x13 && q.return_instruction == 0x8032;
    const bool outline = q.target == 0x4c89 && q.argument == 7 && q.return_instruction == 0x7fd9;
    if ((!screen && !outline) || !millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || !ts || !vs
        || (screen && (!save || !save->accepted || save->next_instruction != 0x4d33))
        || !vga.function_zero_complete || vga.current_mode != 0x0e || vga.original_bios_observed
        || vga.generation != panel.generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text.size() != 2040 || to_hex(sha256(text))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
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
    const auto cs = panel.game_segment;
    if (word(0, 0x024c) != 0 || word(0, 0x024e) != ts || word(0, 0x0244) != 0
        || word(0, 0x0246) != vs
        || word(cs, 0x0107) != 0xa000 || byte(cs, 0xda05) != 4 || byte(cs, 0x07d8) != 0
        || word(cs, 0x4d28) != 7 || word(cs, 0x4d2a) != 15) return out;
    const unsigned row = 0x4982U + 12U * q.argument;
    for (const auto& [start, count] : {std::pair{screen ? 0x802cU : 0x7fd3U, 6U},
        {row, 12U}, {screen ? 0x4d2cU : 0x4c89U, screen ? 0x40U : 0x48U},
        {0x4e17U, 0x38U}, {0x04d8U, 0x16U}, {0x0498U, 0x20U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(vs, start + i) != video[start + i]) return out;
    const std::array<std::uint16_t, 6> expected = screen
        ? std::array<std::uint16_t, 6>{62, 176, 76, 128, 0, 0}
        : std::array<std::uint16_t, 6>{48, 160, 93, 160, 0, 0};
    for (unsigned i = 0; i < expected.size(); ++i)
        if (word(cs, row + 2U * i) != expected[i]) return out;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)), ts, ts, 0});
        const auto handler = session.profile().handler_offsets[4];
        if (handler + 17U > text.size()) return out;
        for (unsigned i = 0; i < 17; ++i)
            if (byte(ts, handler + i) != text[handler + i]) return out;
        const auto background = session.observe_call({1, ts, handler, 4, 0, 0, 0, 0});
        out.effects = {"research-panel-rectangle-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        for (const auto& w : background.writes)
            put({NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? W::byte : W::word, w.value);
        put({NativeRuntimeAddressSpace::dos_segmented, cs, 0x04d7}, W::byte, 0);
        put({NativeRuntimeAddressSpace::dos_segmented, cs, 0xda02}, W::byte, 15);
        put({NativeRuntimeAddressSpace::dos_segmented, cs, 0x011e}, W::byte, 15);
        put({NativeRuntimeAddressSpace::dos_segmented, vs, 0x008d}, W::byte, 0);
        const unsigned top = expected[0] - 4U, bottom = expected[0] + expected[2] + 4U;
        const unsigned left = (expected[1] - 4U) / 4U, right = (expected[1] + expected[3] + 4U) / 4U;
        for (unsigned p = 0; p < 4; ++p) for (unsigned y = top; y < bottom; ++y)
            for (unsigned x = left; x < right; ++x)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), y * 80U + x},
                    W::byte, p < 3 ? 255 : 0);
        out.next_instruction = 0x4d6a;
        out.accepted = true;
        out.error.clear();
    } catch (const std::exception&) { out.effects = {}; }
    return out;
}

} // namespace eon
