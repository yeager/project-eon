#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

enum class MillenniumDosFilePanelGraphicsPhase { video_interrupt, sound_interrupt, returned };
struct MillenniumDosFilePanelGraphicsStep {
    MillenniumDosFilePanelGraphicsPhase phase;
    std::uint16_t instruction, target, ax;
};

namespace detail {
[[nodiscard]] inline bool millennium_file_panel_graphics_code(
    const NativeRuntimeMemory& memory, std::uint16_t cs, std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    for (const auto& [start, size] : {std::pair{0x741dU, 5U}, {0xd0c9U, 0x3bU},
            {0x0124U, 13U}, {0xcfd4U, 9U}, {0xcf8fU, 0x10U}})
        for (unsigned i = 0; i < size; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    return true;
}
} // namespace detail

// $741f calls $d0c9 with AX=0. The selector store occurs even if the
// video service is disabled. Stop before any external interrupt.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelGraphicsStep>
begin_millennium_dos_file_panel_graphics(NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game) {
    if (!detail::millennium_file_panel_graphics_code(memory, cs, game)) return std::nullopt;
    const auto disabled = memory.read_dos_owned_byte(cs, 0x0121);
    if (!disabled || !memory.read_dos_owned_byte(cs, 0xd0c7)
        || !memory.read_dos_owned_byte(cs, 0xd0c8)) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-file-panel-graphics-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xd0c7},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    if (*disabled) return MillenniumDosFilePanelGraphicsStep{
        MillenniumDosFilePanelGraphicsPhase::returned, 0x7422, 0, 0};
    return MillenniumDosFilePanelGraphicsStep{
        MillenniumDosFilePanelGraphicsPhase::video_interrupt, 0x0129, 0x91, 0x13};
}

// The caller must complete the $0129 video interrupt before this step.
// $cfd4 then requests the separate $cf98 sound interrupt with function $10.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelGraphicsStep>
resume_millennium_dos_file_panel_graphics(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, MillenniumDosFilePanelGraphicsPhase completed,
    std::uint16_t returned_instruction, std::uint16_t returned_target) {
    if (!detail::millennium_file_panel_graphics_code(memory, cs, game)
        || memory.read_dos_owned_byte(cs, 0x0121) != 0
        || memory.read_dos_owned_byte(cs, 0xd0c7) != 0
        || memory.read_dos_owned_byte(cs, 0xd0c8) != 0) return std::nullopt;
    if (completed == MillenniumDosFilePanelGraphicsPhase::video_interrupt
        && returned_instruction == 0x0129 && returned_target == 0x91)
        return MillenniumDosFilePanelGraphicsStep{
            MillenniumDosFilePanelGraphicsPhase::sound_interrupt, 0xcf98, 0x95, 0x10};
    if (completed == MillenniumDosFilePanelGraphicsPhase::sound_interrupt
        && returned_instruction == 0xcf98 && returned_target == 0x95)
        return MillenniumDosFilePanelGraphicsStep{
            MillenniumDosFilePanelGraphicsPhase::returned, 0x7422, 0, 0};
    return std::nullopt;
}

} // namespace eon
