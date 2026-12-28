#pragma once

#include "engine/millennium_dos_research_secondary_cursor_hide.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"
#include "engine/millennium_dos_sibm_sample_playback.hpp"

namespace eon {

// $d104(2) first calls $d0c9 with AH=0. When the saved selector has
// both bytes set and policy is at least three, $d123 calls it again.
[[nodiscard]] inline std::optional<unsigned> millennium_dos_secondary_hide_sound_calls(
    std::uint16_t saved, std::uint8_t policy) {
    if (!(saved & 0xffU) || !(saved >> 8U) || policy < 3) return 1;
    // Only the Research panel's admitted selector is established here.
    if (saved != 0x0106 && saved != 0x0109) return std::nullopt;
    return 2;
}

// Fingerprint only the owned save allocation. A later overwrite invalidates
// the receipt even when the far pointer has not changed.
[[nodiscard]] inline std::optional<std::string> fingerprint_millennium_dos_secondary_screen(
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t offset) {
    if (!segment || offset > 0x4200U) return std::nullopt;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(0xbe00);
    for (unsigned i = 0; i < 0xbe00U; ++i) {
        const auto value = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(offset + i));
        if (!value) return std::nullopt;
        bytes.push_back(*value);
    }
    return to_hex(sha256(bytes));
}

// $d104(2) leaves $d0c7 unchanged on its first call.
// The display interrupt is serviced through the owned EGA driver. SIBM's
// selector $0e receives BX=0; an active slot zero is outside this service.
[[nodiscard]] static inline std::optional<MillenniumDosSecondarySoundReturn>
service_millennium_dos_secondary_hide_sound(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosSecondaryHideSoundCall& call,
    std::span<const std::uint8_t> video, std::uint16_t video_segment,
    std::span<const std::uint8_t> sound, std::uint16_t sound_segment,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::string* error = nullptr,
    const MillenniumDosSibmSamplePlayback* completed = nullptr) {
    const auto reject = [&](std::string reason) -> std::optional<MillenniumDosSecondarySoundReturn> {
        if (error) *error = std::move(reason);
        return std::nullopt;
    };
    const bool mcga = vga.current_mode == 0x13;
    if (!call.accepted || !call.generation || !call.segment || call.ax != 2
        || call.target != 0xd104 || call.return_instruction != 0x9ec8
        || !video_segment || !sound_segment || vga.generation != call.generation
        || !vga.function_zero_complete || vga.original_bios_observed || (!mcga && vga.current_mode != 0x0e)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || sound.size() != 2871 || to_hex(sha256(sound))
            != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1")
        return reject("Secondary sound caller, VGA state or media is detached");
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xd104U, 0x24U}, {0xd0c9U, 0x3bU},
             {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(call.segment, start + i) != game[start - 0x100U + i])
                return reject("Secondary sound game code differs at " + std::to_string(start + i));
    const auto enabled = byte(call.segment, 0x0121);
    const auto saved = word(call.segment, 0xd0c7);
    const auto policy = byte(call.segment, 0x0122);
    if (!enabled || !saved || !policy || byte(call.segment, 0x07d8) != 0)
        return reject("Secondary sound selector or cursor state is unowned");
    const auto calls = millennium_dos_secondary_hide_sound_calls(*saved, *policy);
    if (!calls) return reject("Secondary sound selector is outside the admitted Research case");
    if (!*enabled) {
        if (word(0, 0x0244) != 0 || word(0, 0x0246) != video_segment
            || word(0, 0x0254) != 0 || word(0, 0x0256) != sound_segment)
            return reject("Secondary sound interrupt vectors differ");
        try {
            const auto kind = mcga ? MillenniumDosVideoDriverKind::mcga : MillenniumDosVideoDriverKind::ega640;
            const auto profile = parse_millennium_dos_video_driver(video, kind);
            for (const auto& [start, count] : {std::pair{0x0127U, 3U}, {mcga ? 0x0908U : 0x0d37U, mcga ? 10U : 13U}})
                for (unsigned i = 0; i < count; ++i)
                    if (start + i >= video.size() || byte(video_segment, start + i) != video[start + i])
                        return reject("Secondary video driver differs at " + std::to_string(start + i));
            for (unsigned index = 0; index < *calls; ++index) {
                MillenniumDosVideoFunction13InterruptSession retrace(video, kind, video_segment);
                retrace.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129, call.segment, 0x0202});
                retrace.observe_port_read({2, profile.function_thirteen_first_poll_address, 0x03da, 0});
                retrace.observe_port_read({3, profile.function_thirteen_second_poll_address, 0x03da, 8});
                if (mcga) {
                    const auto flag = byte(video_segment, 0x1e5);
                    if (!flag || *flag) return reject("Secondary MCGA retrace flag differs");
                    retrace.observe_mcga_postlude_byte({4, 0x001a, video_segment, 0x01e5, *flag});
                }
                retrace.execute_iret(mcga ? 5 : 4, mcga ? 0x0020 : 0x0012);
                if (!retrace.outcome()) return reject("Secondary retrace has no owned return");
            }
        } catch (const std::exception& e) { return reject(std::string("Secondary retrace: ") + e.what()); }
        for (const auto& [start, count] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0xacfU, 0x35U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(sound_segment, start + i) != sound[start + i])
                    return reject("Secondary SIBM code differs at " + std::to_string(start + i));
        if (sound[0x3c] != 0xcf || sound[0x3d] != 0x0a) return reject("Secondary SIBM entry differs");
        const auto active = byte(sound_segment, 0xcd), initialized = byte(sound_segment, 0x71);
        if (!active || !initialized) return reject("Secondary SIBM enable state is unowned");
        if (*active && *initialized) {
            const auto offset = word(sound_segment, 0x72), segment = word(sound_segment, 0x74);
            if (!offset || !segment || static_cast<unsigned>(*offset) + *calls - 1U > 0xffffU)
                return reject("Secondary SIBM slot pointer is unowned or out of range");
            // First $d0c9($0002) selects BX=0. The optional second
            // $d0c9($0106) selects BX=1. Active playback is a separate boundary.
            for (unsigned slot = 0; slot < *calls; ++slot) {
                const auto state = byte(*segment, *offset + slot);
                if (!state) return reject("Secondary SIBM slot " + std::to_string(slot) + " is unowned");
                if (*state && !(slot == 1 && *state == 1 && completed && completed->complete()
                    && completed->belongs_to(call.generation, sound_segment) && completed->voice_index() == 1))
                    return reject("Secondary SIBM slot " + std::to_string(slot)
                        + " requires playback, state=" + std::to_string(*state));
            }
        }
    }
    return MillenniumDosSecondarySoundReturn{call.generation, call.segment, 2, 0x9ec8, true, false};
}

} // namespace eon
