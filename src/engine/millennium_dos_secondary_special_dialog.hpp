#pragma once

#include "engine/millennium_dos_secondary_special_selection.hpp"
#include "engine/millennium_dos_research_secondary_services.hpp"

namespace eon {

struct MillenniumDosSecondarySpecialDialog {
    bool accepted = false;
    std::uint16_t screen_argument = 0, screen_target = 0;
    std::array<std::uint16_t, 4> indices{}, offsets{}, sizes{};
};

// $830f saves the screen before printing AX-1, [$da2e], AX and
// $010f. The bank streams remain owned input for the normal text renderer.
[[nodiscard]] inline MillenniumDosSecondarySpecialDialog plan_millennium_dos_secondary_special_dialog(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::uint16_t bank_segment,
    const MillenniumDosSecondarySpecialBranch& branch) {
    MillenniumDosSecondarySpecialDialog out;
    if (!cs || !bank_segment || !branch.accepted || branch.target != 0x830f
        || !((branch.next_instruction == 0x9fa6
                && ((branch.ax == 0x6f && branch.dx == 0x62) || (branch.ax == 0x5e && branch.dx == 0x5f)))
            || (branch.next_instruction == 0xa067 && (branch.ax == 0x16b || branch.ax == 0x16d || branch.ax == 0x16f)
                && branch.dx >= 8 && branch.dx < 46)
            || (branch.next_instruction == 0x76e9 && (branch.ax == 0x109 || branch.ax == 0x183)
                && branch.dx < 46))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x830fU, 0x2dU}, {0x0666U, 0x1bU}, {0x05f7U, 0x1bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    if (byte(cs, 0x0116) != static_cast<std::uint8_t>(bank_segment)
        || byte(cs, 0x0117) != static_cast<std::uint8_t>(bank_segment >> 8U)
        || byte(cs, 0xda2e) != branch.dx || byte(cs, 0xda2f) != 0) return out;
    out.indices = {static_cast<std::uint16_t>(branch.ax - 1U), branch.dx, branch.ax, 0x10f};
    for (unsigned n = 0; n < out.indices.size(); ++n) {
        const unsigned ptr = out.indices[n] * 2U;
        if (byte(bank_segment, ptr) != bank[ptr] || byte(bank_segment, ptr + 1U) != bank[ptr + 1U]) return {};
        const unsigned offset = bank[ptr] | (static_cast<unsigned>(bank[ptr + 1U]) << 8U);
        unsigned pos = offset;
        const auto owned = [&](unsigned at) { return at < bank.size() && byte(bank_segment, at) == bank[at]; };
        bool ended = false;
        for (unsigned steps = 0; steps < 128 && pos - offset < 128; ++steps) {
            if (!owned(pos)) return {};
            const auto op = bank[pos++];
            if (!op) { ended = true; break; }
            const unsigned args = op == 0x10 || op == 0x11 ? 1U : op == 0x16 || op == 0x12 ? 2U : 0U;
            if (!args && op < 0x20) return {};
            for (unsigned i = 0; i < args; ++i) if (!owned(pos++)) return {};
        }
        if (!ended) return {};
        out.offsets[n] = static_cast<std::uint16_t>(offset);
        out.sizes[n] = static_cast<std::uint16_t>(pos - offset);
    }
    out.screen_argument = 0x0e; out.screen_target = 0x4d2c; out.accepted = true;
    return out;
}

// After all four streams have returned, $832c calls $d104 with AX=$000e.
// $d104 reads the previous $d0c7 selector and invokes $d0c9; playback and
// retrace must be serviced before accepting the subsequent $8332 return.
[[nodiscard]] inline MillenniumDosSecondarySpecialBranch prepare_millennium_dos_secondary_special_sound(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t instruction,
    const MillenniumDosSecondarySpecialDialog& dialog) {
    MillenniumDosSecondarySpecialBranch out;
    if (!generation || !cs || !dialog.accepted || instruction != 0x832c || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x832cU, 0x0fU}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0xd0c7), hi = byte(0xd0c8), policy = byte(0x0122), enabled = byte(0x0121);
    if (!lo || !hi || !policy || !enabled || byte(0x07d8) != 0) return out;
    const auto saved = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    if (!millennium_dos_secondary_hide_sound_calls(saved, *policy)) return out;
    out.accepted = true; out.ax = 0x0e; out.target = 0xd104; out.next_instruction = 0x8332;
    return out;
}

// Service $d104 for the admitted saved selector $0106. The original first
// calls $d0c9 with AH cleared, then restores the selector when policy >= 3.
// An active SIBM voice requires its own completed playback receipt.
[[nodiscard]] inline bool service_millennium_dos_secondary_special_sound(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, const MillenniumDosSecondarySpecialBranch& call,
    std::span<const std::uint8_t> video, std::uint16_t video_segment,
    std::span<const std::uint8_t> sound, std::uint16_t sound_segment,
    const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosSibmSamplePlayback* voice0 = nullptr,
    const MillenniumDosSibmSamplePlayback* voice1 = nullptr,
    std::uint8_t* required_voice = nullptr) {
    if (required_voice) *required_voice = 0xff;
    if (!generation || !cs || !call.accepted || call.target != 0xd104 || call.ax != 0x0e
        || call.next_instruction != 0x8332 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x832cU, 0x0fU}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return false;
    const auto enabled = byte(cs, 0x0121), policy = byte(cs, 0x0122);
    const auto saved_lo = byte(cs, 0xd0c7), saved_hi = byte(cs, 0xd0c8);
    if (!enabled || !policy || !saved_lo || !saved_hi || byte(cs, 0x07d8) != 0) return false;
    const auto saved = static_cast<std::uint16_t>(*saved_lo | (static_cast<unsigned>(*saved_hi) << 8U));
    const auto calls = millennium_dos_secondary_hide_sound_calls(saved, *policy);
    if (!calls) return false;
    // $d0c9 returns immediately when the video-enable byte is nonzero.
    if (*enabled) return true;
    const bool mcga = vga.current_mode == 0x13;
    if (!video_segment || !sound_segment || vga.generation != generation
        || !vga.function_zero_complete || vga.original_bios_observed || (!mcga && vga.current_mode != 0x0e)
        || sound.size() != 2871 || to_hex(sha256(sound))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return false;
    if (byte(0, 0x0244) != 0 || byte(0, 0x0245) != 0
        || byte(0, 0x0246) != static_cast<std::uint8_t>(video_segment)
        || byte(0, 0x0247) != static_cast<std::uint8_t>(video_segment >> 8U)
        || byte(0, 0x0254) != 0 || byte(0, 0x0255) != 0
        || byte(0, 0x0256) != static_cast<std::uint8_t>(sound_segment)
        || byte(0, 0x0257) != static_cast<std::uint8_t>(sound_segment >> 8U)) return false;
    try {
        const auto kind = mcga ? MillenniumDosVideoDriverKind::mcga : MillenniumDosVideoDriverKind::ega640;
        const auto profile = parse_millennium_dos_video_driver(video, kind);
        for (const auto& [start, count] : {std::pair{0x0127U, 3U},
                 {mcga ? 0x0908U : 0x0d37U, mcga ? 10U : 13U}}) {
            if (start + count > video.size()) return false;
            for (unsigned i = 0; i < count; ++i) if (byte(video_segment, start + i) != video[start + i]) return false;
        }
        for (unsigned i = 0; i < *calls; ++i) {
            MillenniumDosVideoFunction13InterruptSession retrace(video, kind, video_segment);
            retrace.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129, cs, 0x0202});
            retrace.observe_port_read({2, profile.function_thirteen_first_poll_address, 0x03da, 0});
            retrace.observe_port_read({3, profile.function_thirteen_second_poll_address, 0x03da, 8});
            if (mcga) {
                const auto flag = byte(video_segment, 0x1e5);
                if (!flag || *flag) return false;
                retrace.observe_mcga_postlude_byte({4, 0x001a, video_segment, 0x01e5, *flag});
            }
            retrace.execute_iret(mcga ? 5 : 4, mcga ? 0x0020 : 0x0012);
            if (!retrace.outcome()) return false;
        }
    } catch (const std::exception&) { return false; }
    for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < count; ++i) if (byte(sound_segment, start + i) != sound[start + i]) return false;
    const auto active = byte(sound_segment, 0xcd), initialized = byte(sound_segment, 0x71);
    if (!active || !initialized) return false;
    if (!*active || !*initialized) return true;
    const auto lo = byte(sound_segment, 0x72), hi = byte(sound_segment, 0x73);
    const auto sl = byte(sound_segment, 0x74), sh = byte(sound_segment, 0x75);
    if (!lo || !hi || !sl || !sh) return false;
    const unsigned offset = *lo | (static_cast<unsigned>(*hi) << 8U);
    const auto segment = static_cast<std::uint16_t>(*sl | (static_cast<unsigned>(*sh) << 8U));
    for (unsigned slot = 0; slot < *calls; ++slot) {
        const auto state = byte(segment, offset + slot);
        const auto* receipt = slot ? voice1 : voice0;
        if (state == 1 && slot == 1 && !receipt && required_voice) *required_voice = 1;
        if (!state || (*state && !(*state == 1 && receipt && receipt->complete()
                && receipt->belongs_to(generation, sound_segment) && receipt->voice_index() == slot))) return false;
    }
    return true;
}

} // namespace eon
