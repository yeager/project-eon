#pragma once

#include "engine/millennium_dos_file_access_callback.hpp"
#include "engine/millennium_dos_file_access_dispatch.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// An Eon continuation for the $7511/$7519 callback and its tail-jump
// to $c958. The cursor was hidden by the $76dc dispatcher call.
struct MillenniumDosFilePanelSlotCursor {
    std::uint64_t generation = 0;
    std::uint16_t cs = 0, instruction = 0, target = 0;
    std::uint8_t slot = 0;
    bool load = false;
};

[[nodiscard]] inline std::optional<MillenniumDosFilePanelSlotCursor>
begin_millennium_dos_file_panel_slot(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0x76e8 || (prior.next_target != 0x7511 && prior.next_target != 0x7519)
        || prior.cx != prior.next_target || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || game.size() != 54391) return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0x75aa);
    const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0x75ab);
    if (!lo || !hi || static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U)) != prior.next_target)
        return std::nullopt;
    for (unsigned i = 0; i < 8; ++i)
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x0bd7U + i))
            != game[0x0ad7U + i]) return std::nullopt;
    const auto callback = enter_millennium_dos_file_access_callback(memory, prior.game_segment, game, true);
    if (!callback || callback->load != (prior.next_target == 0x7519)) return std::nullopt;
    return MillenniumDosFilePanelSlotCursor{prior.generation, prior.game_segment, 0xc958, 0x0bd7,
        callback->slot, callback->load};
}

// $0bd7 returns immediately for a hidden cursor. The $c958 dispatch
// selects the filename and exposes the DOS call without performing it.
[[nodiscard]] inline std::optional<MillenniumDosFileAccessRequest>
resume_millennium_dos_file_panel_slot(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosFilePanelSlotCursor& prior) {
    if (!prior.generation || !prior.cs || prior.instruction != 0xc958 || prior.target != 0x0bd7
        || prior.slot < 1 || prior.slot > 4
        || memory.read_dos_owned_byte(prior.cs, 0x07d8) != 0
        || memory.read_dos_owned_byte(prior.cs, 0xda13) != prior.slot
        || memory.read_dos_owned_byte(prior.cs, 0x6e92) != (prior.load ? 1 : 0)) return std::nullopt;
    const auto request = dispatch_millennium_dos_file_access_slot(memory, prior.cs, game, true);
    if (!request || request->slot != prior.slot
        || (request->operation == MillenniumDosFileAccessOperation::open_load) != prior.load) return std::nullopt;
    return request;
}

} // namespace eon
