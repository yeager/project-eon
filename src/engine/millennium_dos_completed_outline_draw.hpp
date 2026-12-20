#pragma once

#include "engine/millennium_dos_completed_outline_prefix.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

namespace eon {

// Complete the row-$11 $4d2c outline after its colour call. The $4e4f
// bounds calls precede $4e17. No second screen save occurs here.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_completed_outline(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> text, std::uint16_t ts,
    std::span<const std::uint8_t> video, std::uint16_t vs,
    const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Completed outline requires the owned row $11 and EGA drivers";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0x4d5f || prior.next_target != 0x4e4f
        || prior.si != 0x4a4e || prior.ax != 1 || !ts || !vs
        || prior.research_secondary_saved_generation != prior.generation
        || !vga.function_zero_complete || vga.original_bios_observed || vga.generation != prior.generation
        || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || text.size() != 2040 || to_hex(sha256(text))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    constexpr unsigned required = 0x12aU;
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
    for (const auto& [start, count] : {std::pair{0x4d53U, 0x23U}, {0x4e4fU, 0x27U},
             {0x4e17U, 0x38U}, {0x0b1bU, 0x20U}, {0x04d8U, 0x16U},
             {0x0498U, 0x20U}, {0x0124U, 13U}, {0x49caU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    constexpr std::array<std::uint16_t, 6> row{68, 24, 112, 256, 1, 1};
    for (unsigned i = 0; i < row.size(); ++i)
        if (word(cs, 0x4a4eU + 2U * i) != row[i]) return out;
    if (word(0, 0x024c) != 0 || word(0, 0x024e) != ts || word(0, 0x0244) != 0
        || word(0, 0x0246) != vs || word(cs, 0x0107) != 0xa000 || byte(cs, 0xda05) != 4
        || byte(cs, 0x07d8) != 0 || byte(cs, 0x07d9) != 1) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(vs, start + i) != video[start + i]) return out;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640));
        MillenniumDosInt93TextSession session(text, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(text)), ts, ts, 0});
        const auto handler = session.profile().handler_offsets[4];
        if (handler + 17U > text.size()) return out;
        for (unsigned i = 0; i < 17; ++i) if (byte(ts, handler + i) != text[handler + i]) return out;
        const auto background = session.observe_call({1, ts, handler, 4, 0, 0, 0});
        out.effects = {"millennium-completed-outline-" + std::to_string(prior.generation)
            + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, width, value);
        };
        using W = MemoryTransferElementWidth;
        dos(cs, 0x07e6, W::word, 68); dos(cs, 0x07e8, W::word, 174);
        dos(cs, 0x07e2, W::word, 48); dos(cs, 0x07e4, W::word, 552);
        for (const auto& w : background.writes)
            dos(w.segment, w.offset, w.width_bytes == 1 ? W::byte : W::word, w.value);
        for (const auto& [at, value] : {std::pair{0x4d20U, 64U}, {0x4d22U, 20U},
                 {0x4d24U, 120U}, {0x4d26U, 264U}})
            dos(cs, at, W::word, static_cast<std::uint16_t>(value));
        dos(cs, 0x04d7, W::byte, 0); dos(cs, 0xda02, W::byte, 15);
        dos(cs, 0x011e, W::byte, 15); dos(vs, 0x008d, W::byte, 0);
        for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 64; y < 184; ++y)
            for (unsigned x = 5; x < 71; ++x)
                put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                    W::byte, plane < 3 ? 255 : 0);
        out.checkpoint = prior;
        out.checkpoint.next_instruction = 0x9d22; out.checkpoint.next_target = 0;
        out.accepted = true; out.error.clear();
    } catch (const std::exception&) { out.effects = {}; }
    return out;
}

} // namespace eon
