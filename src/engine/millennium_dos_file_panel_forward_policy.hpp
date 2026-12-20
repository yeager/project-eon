#pragma once

#include "engine/millennium_dos_file_panel_original_scan.hpp"
#include "engine/millennium_dos_file_panel_caller.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

// Eon normalizes only the two string operations at $c9d5/$c9e1. This is
// a native policy, not an observation of the original processor's DF.
enum class MillenniumDosFilePanelStringPolicy { eon_forward_table };

struct MillenniumDosFilePanelForwardResult {
    MillenniumDosFilePanelStringPolicy policy = MillenniumDosFilePanelStringPolicy::eon_forward_table;
    MillenniumDosFilePanelScanRequest next;
    std::uint16_t ax = 0;
};

[[nodiscard]] inline std::optional<MillenniumDosFilePanelForwardResult>
resume_millennium_dos_file_panel_forward_eon(const MillenniumDosSaveSession& save,
    NativeRuntimeMemory& memory, std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation
        || !millennium_dos_file_panel_owned_caller(memory, prior.game_segment, game, prior.cx)
        || prior.next_instruction != 0xc9d5
        || prior.next_target || prior.si != 0xc582 || prior.dx != 0xc56c || prior.remaining != 4
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || save.sha256() != "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7")
        return std::nullopt;
    const auto cs = prior.game_segment;
    for (unsigned at = 0xc9d5; at < 0xc9ed; ++at)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)) != game[at - 0x100U])
            return std::nullopt;
    const auto bytes = save.serialized_bytes();
    if (bytes.size() < 26) return std::nullopt;
    for (unsigned i = 0; i < 26; ++i)
        if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc56cU + i)) != bytes[i])
            return std::nullopt;
    // The following forward projection is an explicit Eon policy. The
    // contiguous destination and subsequent $c9ea table scan establish the
    // layout, while the original live DF remains unknown.
    const MillenniumDosFilePanelOriginalHeaderRead read{0xc9d5, 0xc582, 5};
    const auto next = resume_millennium_dos_original_first_slot_header(memory, cs, read, true);
    if (!next) return std::nullopt;
    const auto ax = static_cast<std::uint16_t>(bytes[0x18] | (static_cast<unsigned>(bytes[0x19]) << 8U));
    return MillenniumDosFilePanelForwardResult{MillenniumDosFilePanelStringPolicy::eon_forward_table, *next, ax};
}

} // namespace eon
