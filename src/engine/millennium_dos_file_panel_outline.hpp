#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// $4d33 resumes the file-panel screen save. The table lookup and colour
// call precede all outline drawing, so keep that service as a boundary.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_file_panel_outline(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "File panel outline requires owned row $22 and the screen-save return";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x7415 || prior.next_instruction != 0x4d33
        || prior.next_target || prior.ax != 0x22 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x4d33U, 0x30U}, {0x4e4fU, 0x27U},
             {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x0131U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    constexpr std::array<std::uint16_t, 6> row{0x26, 8, 0x44, 0x130, 15, 1};
    constexpr unsigned at = 0x4b1a;
    for (unsigned i = 0; i < row.size(); ++i)
        if (byte(at + 2U * i) != static_cast<std::uint8_t>(row[i])
            || byte(at + 2U * i + 1U) != static_cast<std::uint8_t>(row[i] >> 8U)) return out;
    out.checkpoint = prior;
    out.checkpoint.si = at;
    out.checkpoint.ax = row[4];
    out.checkpoint.next_instruction = 0x4d53;
    out.checkpoint.next_target = 0x06cf;
    out.accepted = true;
    out.error.clear();
    return out;
}

struct MillenniumDosFilePanelGeometry {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    // Each request contains AX, CX and DX for INT $33.
    std::array<std::array<std::uint16_t, 3>, 2> mouse_requests{};
    std::uint16_t return_instruction = 0, resume_target = 0;
};

// After the colour service returns, $4e4f sets vertical and horizontal
// limits. The caller must service both mouse requests in order before
// reporting the return to $4d5f.
[[nodiscard]] inline MillenniumDosFilePanelGeometry
prepare_millennium_dos_file_panel_geometry(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosFilePanelGeometry out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x7415 || prior.next_instruction != 0x4d53
        || prior.next_target != 0x06cf || prior.si != 0x4b1a || prior.ax != 15
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x4d53U, 0x23U}, {0x4e4fU, 0x27U},
             {0x0b1bU, 0x20U}, {0x4b1aU, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0x011f) != 15) return out;
    out.mouse_requests = {{{8, 38, 100}, {7, 16, 616}}};
    out.effects = {"millennium-file-panel-mouse-limits-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x07e6U, 38U}, {0x07e8U, 100U},
             {0x07e2U, 16U}, {0x07e4U, 616U}})
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(value)});
    out.return_instruction = 0x4d5f; out.resume_target = 0x4e17; out.accepted = true;
    return out;
}

} // namespace eon
