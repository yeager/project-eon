#pragma once

#include "engine/millennium_dos_research_panel_coordinator.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosResearchPanelOutline {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    // Each OUT AX is represented as its index and data port bytes.
    std::vector<MillenniumDosInt93EgaPortWrite> ports;
    std::uint16_t next_instruction = 0;
};

// The $4c89 row-7 path skips $4e4f because its pattern word is zero.
// Consequently $91/7 receives the original row, not the expanded $4d20
// rectangle used by $4d2c. The caller publishes the effects and VGA state
// together after validating the returned port sequence.
[[nodiscard]] inline MillenniumDosResearchPanelOutline draw_millennium_dos_research_panel_outline(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosResearchPanelCheckpoint& panel,
    std::span<const std::uint8_t> text, std::uint16_t ts,
    std::span<const std::uint8_t> video, std::uint16_t vs) {
    MillenniumDosResearchPanelOutline out;
    out.error = "Research outline requires the owned $4c89 row and EGA state";
    const auto& q = panel.request;
    constexpr unsigned required_gc = (1U << 5U) | (1U << 6U);
    out.error = "Research outline request or memory revision is detached";
    if (q.target != 0x4c89 || q.argument != 7 || q.return_instruction != 0x7fd9
        || !millennium_dos_research_panel_receipt_matches(panel, q, memory)
        || memory.revision() != q.memory_revision || !ts || !vs) return out;
    out.error = "Research outline requires known EGA write-mode-zero registers";
    if (!vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (vga.ega_mode_graphics_controller_known_mask & required_gc) != required_gc
        || vga.ega_mode_graphics_controller_registers[5] != 0
        || vga.ega_mode_graphics_controller_registers[6] != 5
        || !(vga.ega_sequencer_known_mask & 4U) || vga.ega_sequencer_registers[2] > 15) return out;
    out.error = "Research outline requires admitted game and drivers";
    if (game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text.size() != 2040 || to_hex(sha256(text))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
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
    out.error = "Research outline requires owned interrupt vectors and driver bounds";
    if (word(0, 0x24c) != 0 || word(0, 0x24e) != ts || word(0, 0x244) != 0 || word(0, 0x246) != vs
        || byte(cs, 0xda05) != 4 || byte(cs, 0x07d8) != 0 || word(cs, 0x0107) != 0xa000
        || word(vs, 0x82) != 0 || word(vs, 0x84) != 0 || word(vs, 0x86) != 199
        || word(vs, 0x88) != 319 || byte(vs, 0x8d) != 0) return out;
    out.error = "Research outline game code is detached";
    for (const auto& [start, count] : {std::pair{0x7fd0U, 9U}, {0x4c89U, 0x48U},
             {0x49d6U, 12U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x06cfU, 0x0cU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i) {
            if (byte(cs, start + i) != game[start - 0x100U + i]) {
                out.error += " at " + std::to_string(start + i);
                return out;
            }
        }
    out.error = "Research outline video driver bytes are detached";
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x0571U, 0x107U}, {0x0678U, 0x1fU}, {0x0c31U, 0x1dU}})
        for (unsigned i = 0; i < count; ++i) {
            if (byte(vs, start + i) != video[start + i]) {
                out.error += " at " + std::to_string(start + i);
                return out;
            }
        }
    constexpr std::array<std::uint16_t, 6> row{48, 160, 93, 160, 0, 0};
    out.error = "Research outline row seven is detached";
    for (unsigned i = 0; i < row.size(); ++i)
        if (word(cs, 0x49d6U + 2U * i) != row[i]) return out;
    out.error = "Research outline color table is detached";
    const auto color_count = byte(vs, 0x8a), color_index = byte(vs, 0x8e);
    if (!color_count || !*color_count || !color_index) return out;
    const unsigned color_table = 0x6eU + 4U * *color_index;
    const auto color_ax = word(vs, color_table), color_dx = word(vs, color_table + 2U);
    if (!color_ax || !color_dx || *color_ax != 0 || *color_dx != 0xa000) return out;
    out.error = "Research outline text driver is detached";
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)), ts, ts, 0});
        const auto handler = session.profile().handler_offsets[5];
        if (handler + 17U > text.size()) return out;
        for (unsigned i = 0; i < 17; ++i)
            if (byte(ts, handler + i) != text[handler + i]) return out;
        const auto foreground = session.observe_call({1, ts, handler, 5, 0, 0, 0});
        out.effects = {"research-panel-outline-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        using W = MemoryTransferElementWidth;
        const auto dos = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, value);
        };
        dos(cs, 0x011f, W::byte, 0);
        for (const auto& write : foreground.writes)
            dos(write.segment, write.offset, write.width_bytes == 1 ? W::byte : W::word, write.value);
        dos(cs, 0x04d7, W::byte, 0);
        // $4d8 tail-jumps to $498 with AL=$0f after setting the
        // background. Its OUT at $4b5 replaces the cursor's plane mask.
        dos(cs, 0xda02, W::byte, 15);
        dos(cs, 0x011e, W::byte, 15);
        dos(vs, 0x8b, W::byte, 0);
        dos(vs, 0x7e, W::word, *color_ax);
        dos(vs, 0x80, W::word, *color_dx);
        const auto port = [&](std::uint8_t index, std::uint8_t value) {
            out.ports.push_back({0x3ce, index}); out.ports.push_back({0x3cf, value});
        };
        port(0, 0); port(1, 15); port(3, 0);
        for (unsigned y = 48; y < 141; ++y) {
            // Both horizontal edges are byte aligned. The first partial
            // mask is skipped, followed by 39 full bytes and the last byte.
            port(8, 0xff); port(8, 0xff);
            for (unsigned p = 0; p < 4; ++p) for (unsigned x = 40; x < 80; ++x)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), y * 80U + x}, W::byte, 0);
        }
        port(0, 0); port(1, 0); port(3, 0); port(8, 0xff);
        out.next_instruction = 0x7fd9;
        out.accepted = true; out.error.clear();
    } catch (const std::exception&) { out.effects = {}; out.ports.clear(); }
    return out;
}

} // namespace eon
