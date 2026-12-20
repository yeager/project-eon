#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct MillenniumDosFilePanelSetupStep {
    std::uint16_t instruction, target, ax;
};

namespace detail {
[[nodiscard]] inline bool millennium_file_panel_setup_code(const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::span<const std::uint8_t> game) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (unsigned at = 0x741d; at < 0x742b; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) != game[at - 0x100U])
            return false;
    return true;
}
} // namespace detail

// $7422 loads AX=$22 before calling $4d2c. No callee effects are inferred.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelSetupStep>
begin_millennium_dos_file_panel_setup(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game) {
    if (!detail::millennium_file_panel_setup_code(memory, cs, game)) return std::nullopt;
    return MillenniumDosFilePanelSetupStep{0x7425, 0x4d2c, 0x22};
}

// The caller must service the complete $4d2c call before reporting its return.
// $7428 then calls $c980 with no separately encoded immediate AX.
[[nodiscard]] inline std::optional<MillenniumDosFilePanelSetupStep>
resume_millennium_dos_file_panel_setup(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game, std::uint16_t call, std::uint16_t target,
    std::uint16_t returned_to, std::uint16_t returned_ax) {
    if (!detail::millennium_file_panel_setup_code(memory, cs, game)) return std::nullopt;
    if (call == 0x7425 && target == 0x4d2c && returned_to == 0x7428)
        return MillenniumDosFilePanelSetupStep{0x7428, 0xc980, returned_ax};
    return std::nullopt;
}

} // namespace eon
