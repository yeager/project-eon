#pragma once

#include "engine/millennium_dos_file_access_error_display.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <algorithm>

namespace eon {

struct MillenniumDosFileErrorCloseResult {
    std::uint16_t requested_handle = 0, ax = 0;
    bool carry = false;
    MillenniumDosFilePanelStep next;
};

// The failed open/create did not allocate a handle. $0596 nevertheless
// submits $da00 as BX. Eon admits only the invalid-handle case, and refuses
// to close any live virtual handle. No host descriptor is touched.
[[nodiscard]] inline std::optional<MillenniumDosFileErrorCloseResult>
close_millennium_dos_file_error_handle(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, const MillenniumDosFileAccessContinuation& returned,
    MillenniumDosFilePanelStep call, std::span<const std::uint16_t> live_virtual_handles) {
    if (call.instruction != 0xc66f || call.target != 0x0596
        || !select_millennium_dos_file_access_error_message(memory, cs, game, returned)
        || std::ranges::find(live_virtual_handles, returned.handle_or_error) != live_virtual_handles.end())
        return std::nullopt;
    for (const auto& [start, count] : {std::pair{0xc669U, 0x0cU}, {0x0596U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    // DOS error 6, invalid handle. The caller does not branch on carry/AX.
    return MillenniumDosFileErrorCloseResult{returned.handle_or_error, 6, true, {0xc672, 0x0b9d}};
}

enum class MillenniumDosFileErrorInputPhase { release, press, complete };
struct MillenniumDosFileErrorInputPoll {
    MillenniumDosFileErrorInputPhase phase = MillenniumDosFileErrorInputPhase::release;
    MillenniumDosFilePanelStep next;
};

// $0b9d waits for release, then a new press. Keyboard samples come from
// owned game bytes. Mouse samples represent one Eon-owned INT $33h result
// per invocation. A pending poll must be resumed with a fresh sample.
[[nodiscard]] inline std::optional<MillenniumDosFileErrorInputPoll>
poll_millennium_dos_file_error_input(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, MillenniumDosFilePanelStep call,
    MillenniumDosFileErrorInputPhase phase, std::optional<MillenniumDosMouseState> mouse) {
    using Phase = MillenniumDosFileErrorInputPhase;
    if (!cs || call.instruction != 0xc672 || call.target != 0x0b9d
        || (phase != Phase::release && phase != Phase::press)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    for (const auto& [start, count] : {std::pair{0xc66cU, 9U}, {0x0b9dU, 0x3aU}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return std::nullopt;
    const auto keyboard = memory.read_dos_owned_byte(cs, 0x07f9);
    if (!keyboard || *keyboard > 1) return std::nullopt;
    bool held;
    if (*keyboard) {
        const auto keypad = memory.read_dos_owned_byte(cs, 0x2f36);
        const auto space = memory.read_dos_owned_byte(cs, 0x2f23);
        if (!keypad || !space) return std::nullopt;
        held = *keypad || *space;
    } else {
        if (memory.read_dos_owned_byte(cs, 0x07d9) != 1 || !mouse || mouse->buttons > 3)
            return std::nullopt;
        held = (mouse->buttons & 1U) != 0;
    }
    if (phase == Phase::release)
        return MillenniumDosFileErrorInputPoll{held ? Phase::release : Phase::press, call};
    return held ? MillenniumDosFileErrorInputPoll{Phase::complete, {0xc980, 0}}
                : MillenniumDosFileErrorInputPoll{Phase::press, call};
}

} // namespace eon
