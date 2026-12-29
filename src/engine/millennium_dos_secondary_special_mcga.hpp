#pragma once

#include "engine/millennium_dos_secondary_special_render.hpp"
#include "engine/millennium_dos_f4_ega_rectangle.hpp"
#include "engine/millennium_dos_f4_ega_screen_save.hpp"
#include "engine/millennium_dos_mcga_map_screen.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// $830f calls $4d2c. In mode 1, $4b70 copies the same linear aperture
// used by the map. The caller retains the save receipt and checks its hash.
[[nodiscard]] inline MillenniumDosF4EgaScreenSave save_millennium_dos_mcga_secondary_special_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    const MillenniumDosSecondarySpecialDialog& dialog) {
    MillenniumDosF4EgaScreenSave out;
    out.error = "MCGA secondary special save requires owned $830f and aperture";
    if (!generation || !cs || !dialog.accepted || dialog.screen_argument != 0x0e
        || dialog.screen_target != 0x4d2c || !vga.function_zero_complete || vga.current_mode != 0x13
        || vga.original_bios_observed || vga.generation != generation || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x830fU, 0x0dU}, {0x4d2cU, 10U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto offset = word(0x010a), destination = word(0x010c);
    if (word(0x0107) != 0xa000 || byte(0xda05) != 1 || byte(0x07d8) != 0
        || !offset || !destination || !*destination || *offset > 0x4200U) return out;
    const auto physical = static_cast<std::uint32_t>(*destination) * 16U + *offset;
    const auto code = static_cast<std::uint32_t>(cs) * 16U;
    if (physical + 0xbe00U > 0xa0000U || (physical < code + 0x10000U
        && physical + 0xbe00U > code)) return out;
    auto copy = copy_millennium_dos_mcga_map_screen(memory, {generation, *destination, *offset}, false);
    if (!copy) return out;
    out.effects = std::move(*copy);
    out.next_instruction = 0x4d33;
    out.accepted = true;
    out.error.clear();
    return out;
}

// The descriptor $0e has no mouse-bound call. $4e17 expands it by four
// pixels. The MCGA driver fills the linear aperture and copies border bytes.
[[nodiscard]] inline MillenniumDosF4EgaRectangle draw_millennium_dos_mcga_secondary_special_rectangle(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, const MillenniumDosPostGxSequenceCheckpoint& sequence,
    std::span<const std::uint8_t> text, std::uint16_t text_segment,
    std::span<const std::uint8_t> video, std::uint16_t video_segment) {
    MillenniumDosF4EgaRectangle out;
    out.requires_vga_port_commit = false;
    out.error = "MCGA secondary special rectangle requires owned caller and drivers";
    if (!sequence.generation || !sequence.game_segment || !sequence.eon_owned || !sequence.map_navigation
        || !sequence.secondary_special_active || sequence.original_execution_observed
        || sequence.next_instruction != 0x4d33 || sequence.next_target || sequence.ax != 0x0e
        || !text_segment || !video_segment || !vga.function_zero_complete || vga.original_bios_observed
        || vga.generation != sequence.generation || vga.current_mode != 0x13
        || video.size() != 4366 || to_hex(sha256(video))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228") return out;
    const auto cs = sequence.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x830fU, 0x0dU}, {0x4a2aU, 12U}, {0x4d2cU, 0x40U},
             {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x04d8U, 0x17U}, {0x0498U, 0x20U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    constexpr std::array<unsigned, 6> row{94, 80, 52, 160, 12, 0};
    for (unsigned i = 0; i < row.size(); ++i) if (word(cs, 0x4a2aU + 2U * i) != row[i]) return out;
    if (word(cs, 0x4d28) != 7 || word(cs, 0x4d2a) != 15 || byte(cs, 0xda05) != 1
        || byte(cs, 0x07d8) != 0 || word(0, 0x024c) != 0 || word(0, 0x024e) != text_segment
        || word(0, 0x0244) != 0 || word(0, 0x0246) != video_segment
        || word(video_segment, 0xa0) != 0 || word(video_segment, 0xa2) != 0xa000
        || word(video_segment, 0xa4) != 0 || word(video_segment, 0xa6) != 0
        || word(video_segment, 0xa8) != 199 || word(video_segment, 0xaa) != 319) return out;
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x30cU, 0x14U},
             {0x319U, 7U}, {0x572U, 0xc0U}, {0x815U, 0x0bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(video_segment, start + i) != video[start + i]) return out;
    const auto fill = byte(video_segment, 0xb4), state = byte(video_segment, 0xb0);
    if (!fill || !state) return out;
    const auto colour = step_millennium_dos_mcga_analysis_text(game, text, memory, vga, cs, text_segment, 5, 12);
    if (!colour.accepted) { out.error = colour.error; return out; }
    out.effects = {"millennium-mcga-secondary-special-rectangle-" + std::to_string(sequence.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto dos = [&](std::uint16_t seg, unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (auto effect : colour.effects.effects) {
        effect.order = out.effects.effects.size() + 1U; out.effects.effects.push_back(effect);
    }
    // The AH=5 colour service above already writes $011f.
    for (const auto& [at, value] : {std::pair{0x4d20U, 90U}, {0x4d22U, 76U}, {0x4d24U, 60U}, {0x4d26U, 168U}})
        dos(cs, at, W::word, static_cast<std::uint16_t>(value));
    dos(cs, 0x04d7, W::byte, 0); dos(video_segment, 0xaf, W::byte, 0);
    dos(cs, 0xda02, W::byte, 15); dos(cs, 0x011e, W::byte, 15);
    dos(video_segment, 0x65b, W::byte, *state);
    std::map<unsigned, std::uint8_t> pixels;
    for (unsigned y = 94; y < 146; ++y) for (unsigned x = 80; x < 240; ++x) pixels[y * 320U + x] = *fill;
    const auto pixel = [&](unsigned x, unsigned y, unsigned source) {
        const auto value = byte(cs, source);
        if (!value) return false;
        pixels[y * 320U + x] = *value;
        return true;
    };
    const auto border = [&](unsigned y, unsigned source) {
        for (unsigned x = 0; x < 4; ++x) if (!pixel(76 + x, y, source + x)) return false;
        for (unsigned x = 0; x < 158; ++x) if (!pixel(80 + x, y, source + 4 + (x & 1U))) return false;
        for (unsigned x = 0; x < 6; ++x) if (!pixel(238 + x, y, source + 6 + x)) return false;
        return true;
    };
    for (unsigned y = 0; y < 4; ++y) if (!border(90 + y, 0x4cd9U + y * 12U)) return {};
    for (unsigned y = 94; y < 146; ++y) for (unsigned x = 0; x < 4; ++x)
        if (!pixel(76 + x, y, 0x4cd1U + x) || !pixel(238 + x, y, 0x4cd5U + x)) return {};
    for (unsigned y = 0; y < 4; ++y) if (!border(146 + y, 0x4cd9U + (3U - y) * 12U)) return {};
    for (const auto& [at, value] : pixels) dos(0xa000, at, W::byte, value);
    out.next_instruction = 0x8318;
    out.accepted = true; out.error.clear();
    return out;
}

[[nodiscard]] inline MillenniumDosF4EgaScreenRestore restore_millennium_dos_mcga_secondary_special_screen(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint64_t generation, std::uint16_t cs,
    std::uint16_t instruction, MillenniumDosF4SavedScreen saved, std::uint64_t saved_generation) {
    MillenniumDosF4EgaScreenRestore out;
    out.error = "MCGA secondary special restore requires owned $8335 and saved aperture";
    if (!generation || !cs || instruction != 0x8335 || saved_generation != generation
        || !saved.segment || saved.offset > 0x4200U || vga.generation != generation
        || !vga.function_zero_complete || vga.original_bios_observed || vga.current_mode != 0x13
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8335U, 7U}, {0x4bf7U, 0x70U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (word(0x0107) != 0xa000 || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || byte(0xda05) != 1 || byte(0x07d8) != 0) return out;
    auto copy = copy_millennium_dos_mcga_map_screen(memory, {generation, saved.segment, saved.offset}, true);
    if (!copy) return out;
    out.effects = std::move(*copy);
    out.next_instruction = 0x8338; out.accepted = true; out.error.clear();
    return out;
}

} // namespace eon
