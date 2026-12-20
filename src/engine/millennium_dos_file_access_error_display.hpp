#pragma once

#include "engine/millennium_dos_file_access_error_message.hpp"
#include "engine/millennium_dos_file_panel_draw.hpp"
#include "engine/millennium_dos_file_panel_entry.hpp"
#include <tuple>

namespace eon {

// The error path uses the same $23 rectangle as the first file-panel
// initializer. The saved AX is the subsequent indexed sound request.
[[nodiscard]] inline MillenniumDosFilePanelDraw
draw_millennium_dos_file_access_error_rectangle(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::span<const std::uint8_t> video, std::uint16_t video_segment, std::uint16_t cs,
    const MillenniumDosFileAccessContinuation& returned) {
    MillenniumDosFilePanelDraw out;
    const auto message = select_millennium_dos_file_access_error_message(memory, cs, game, returned);
    out.error = "File error rectangle lacks admitted message or video state";
    if (!message || !vga.generation || !video_segment || !vga.function_zero_complete
        || vga.original_bios_observed || vga.current_mode != 0x0e
        || vga.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || video.size() != 4632 || to_hex(sha256(video))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a") return out;
    // Function $07 writes GC0/1/3/8 before the first pixel write.
    constexpr unsigned required = 1U << 5U;
    const auto& gc = vga.ega_mode_graphics_controller_registers;
    out.error = "File error rectangle lacks the EGA register profile";
    if ((vga.ega_mode_graphics_controller_known_mask & required) != required
        || (gc[5] & 3U)) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xc661U, 0x14U}, {0x4d36U, 0x35U},
             {0x4e17U, 0x38U}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U},
             {0x0bd7U, 8U}, {0x4b26U, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start + i - 0x100U]) {
                out.error = "File error rectangle has detached game code at " + std::to_string(start + i);
                return out;
            }
    // Row $23 is (56,24,40,120,7,0); the source expands each edge by 4.
    constexpr std::array<std::uint16_t, 6> row{56, 24, 40, 120, 7, 0};
    for (unsigned i = 0; i < row.size(); ++i)
        if (byte(cs, 0x4b26U + 2U * i) != (row[i] & 0xffU)
            || byte(cs, 0x4b27U + 2U * i) != (row[i] >> 8U)) {
            out.error = "File error rectangle has detached geometry";
            return out;
        }
    // $011f is the prior text foreground. The rectangle takes its colors
    // from row $23 and writes $011e/$da02 independently of that foreground.
    for (const auto& [seg, at, expected] : {std::tuple{cs, 0x07d8U, 0U}, {cs, 0xda05U, 4U},
             {std::uint16_t{0}, 0x0244U, 0U}, {std::uint16_t{0}, 0x0245U, 0U},
             {std::uint16_t{0}, 0x0246U, static_cast<unsigned>(video_segment & 0xffU)},
             {std::uint16_t{0}, 0x0247U, static_cast<unsigned>(video_segment >> 8U)}}) {
        const auto actual = byte(seg, at);
        if (actual != expected) {
            out.error = "File error rectangle has detached state at " + std::to_string(seg) + ":"
                + std::to_string(at) + " value " + (actual ? std::to_string(*actual) : "unowned")
                + " expected " + std::to_string(expected);
            return out;
        }
    }
    for (const auto& [start, count] : {std::pair{0U, 0x40U}, {0x027aU, 0x28U},
             {0x029bU, 8U}, {0x02a3U, 0x75U}, {0x0571U, 0x107U}, {0x0b31U, 0xe6U}, {0x0c17U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(video_segment, start + i) != video[start + i]) {
                out.error = "File error rectangle has detached video code at " + std::to_string(start + i);
                return out;
            }
    try { static_cast<void>(parse_millennium_dos_video_driver(video, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return out; }
    out.effects = {"millennium-file-error-rectangle-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](NativeRuntimeLocation at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U, at, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (const auto& [at, value] : {std::pair{0x4d20U, 52U}, {0x4d22U, 20U}, {0x4d24U, 48U}, {0x4d26U, 128U}})
        put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, W::word, static_cast<std::uint16_t>(value));
    for (const auto& [at, value] : {std::pair{0x04d7U, 0U}, {0xda02U, 15U}, {0x011eU, 15U}, {0x011fU, 7U}})
        put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, W::byte, static_cast<std::uint16_t>(value));
    put({NativeRuntimeAddressSpace::dos_segmented, video_segment, 0x008d}, W::byte, 0);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 52; y < 100; ++y) for (unsigned x = 5; x < 37; ++x)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), y * 80U + x},
                W::byte, plane < 3 ? 255 : 0);
    out.ega_graphics_controller_writes = 17U + 6U * 48U;
    out.return_instruction = 0xc668; out.accepted = true; out.error.clear();
    return out;
}

// Once the rectangle service has returned, POP AX restores the selected
// index and the caller requests the indexed text service $0666.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelStep>
finish_millennium_dos_file_access_error_rectangle(const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> game, std::uint16_t cs,
    const MillenniumDosFileAccessContinuation& returned, const MillenniumDosFilePanelDraw& draw) {
    const auto message = select_millennium_dos_file_access_error_message(memory, cs, game, returned);
    if (!message || !draw.accepted || draw.return_instruction != 0xc668
        || draw.effects.effects.empty()) return std::nullopt;
    for (unsigned y = 52; y < 100; ++y) for (unsigned x = 5; x < 37; ++x)
        for (unsigned plane = 0; plane < 4; ++plane)
            if (memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                static_cast<std::uint16_t>(plane), y * 80U + x}) != (plane < 3 ? 255 : 0))
                return std::nullopt;
    return MillenniumDosFilePanelStep{0xc66c, 0x0666};
}

// Each return must come from the requested service. The close wrapper
// performs DOS I/O and the following input service may block.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelStep>
advance_millennium_dos_file_access_error_service(const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> game, std::uint16_t cs,
    MillenniumDosFilePanelStep completed) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (unsigned at = 0xc669; at < 0xc675; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) != game[at - 0x100U])
            return std::nullopt;
    if (completed.instruction == 0xc66c && completed.target == 0x0666)
        return MillenniumDosFilePanelStep{0xc66f, 0x0596};
    if (completed.instruction == 0xc66f && completed.target == 0x0596)
        return MillenniumDosFilePanelStep{0xc672, 0x0b9d};
    if (completed.instruction == 0xc672 && completed.target == 0x0b9d)
        return MillenniumDosFilePanelStep{0xc980, 0};
    return std::nullopt;
}

} // namespace eon
