#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosFilePanelStep {
    std::uint16_t instruction = 0, target = 0;
};

// $7415 is the sixth top-bar callback. The caller establishes the
// invocation through $76cf, including the preceding cursor/video calls.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelStep>
enter_millennium_dos_file_panel(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, bool callback_entered) {
    if (!callback_entered || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, size] : {std::pair{0x2fe7U, 8U}, {0x7415U, 0x40U},
            {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return std::nullopt;
    const auto lo = byte(0xa19e), hi = byte(0xa19f);
    if (!lo || !hi || byte(0xda3a) != 0 || byte(0x75a9) != 0x35 || byte(0xda13) != 5
        || byte(0x75aa) != 0x15 || byte(0x75ab) != 0x74) return std::nullopt;
    if (*lo || *hi) return MillenniumDosFilePanelStep{0x741c, 0};
    return MillenniumDosFilePanelStep{0x741f, 0xd0c9};
}

// After $d0c9, $4d2c and $c980 have returned, $742b saves the
// old hit-test settings and activates the twelve-record file panel.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelStep>
activate_millennium_dos_file_panel(NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, bool file_panel_call_returned) {
    if (!file_panel_call_returned || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, size] : {std::pair{0x7415U, 0x40U}, {0x3207U, 0x60U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return std::nullopt;
    const auto second = byte(0x75a8), third = byte(0x75ae);
    const auto lo = byte(0x75ac), hi = byte(0x75ad);
    for (unsigned at : {0x740fU, 0x7410U, 0x7411U, 0x7412U, 0x75a6U, 0x75a7U})
        if (!byte(at)) return std::nullopt;
    if (!second || !third || !lo || !hi) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-file-panel-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x7412, *second); put(0x740f, *third); put(0x7410, *lo); put(0x7411, *hi);
    put(0x75a8, 12); put(0x75ae, 0); put(0x75a6, 0x07); put(0x75a7, 0x32);
    if (!memory.apply(effects).accepted) return std::nullopt;
    return MillenniumDosFilePanelStep{0x744d, 0x09fa};
}

// $744d calls the mouse service until the returned left-button bit clears.
[[nodiscard]] inline MillenniumDosFilePanelStep
resume_millennium_dos_file_panel_mouse_wait(std::uint8_t returned_buttons) {
    return (returned_buttons & 1U) ? MillenniumDosFilePanelStep{0x744d, 0x09fa}
                                  : MillenniumDosFilePanelStep{0x7454, 0};
}

} // namespace eon
