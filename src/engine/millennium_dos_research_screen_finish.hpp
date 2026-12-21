#pragma once

#include "engine/millennium_dos_research_screen_save_host.hpp"
#include "engine/millennium_dos_f4_ega_rectangle.hpp"

namespace eon {

// Complete the $4d2c($05) rectangle and return to the $b060 call of
// $9dd5. The saved screen must still match the earlier $b05d copy.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult finish_millennium_dos_research_object_screen(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> text,
    std::uint16_t text_segment, std::span<const std::uint8_t> video, std::uint16_t video_segment,
    const MillenniumDosResearchScreenSaveReceipt& receipt, NativeRuntimeMemory& memory,
    MillenniumDosVirtualVgaEonCompatibilityService& vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research rectangle requires its owned screen-save receipt";
    const auto& prior = receipt.checkpoint;
    if (!receipt.accepted || !prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.ax != 5
        || prior.next_instruction != 0x4d33 || prior.next_target
        || receipt.saved.generation != prior.generation || !receipt.saved.segment
        || receipt.saved.offset > 0x4200 || receipt.sha256.size() != 64) return out;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(0xbe00);
    for (unsigned i = 0; i < 0xbe00U; ++i) {
        const auto value = memory.read_dos_owned_byte(receipt.saved.segment,
            static_cast<std::uint16_t>(receipt.saved.offset + i));
        if (!value) return out;
        bytes.push_back(*value);
    }
    if (to_hex(sha256(bytes)) != receipt.sha256) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    if (byte(0x010a) != static_cast<std::uint8_t>(receipt.saved.offset)
        || byte(0x010b) != static_cast<std::uint8_t>(receipt.saved.offset >> 8U)
        || byte(0x010c) != static_cast<std::uint8_t>(receipt.saved.segment)
        || byte(0x010d) != static_cast<std::uint8_t>(receipt.saved.segment >> 8U)
        || byte(0xda13) != 5) return out;
    if (game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (unsigned i = 0; i < 0x16; ++i)
        if (byte(static_cast<std::uint16_t>(0xb055U + i)) != game[0xaf55U + i]) return out;
    MillenniumDosF4EgaScreenSave saved;
    saved.accepted = true; saved.next_instruction = 0x4d33;
    auto scratch = memory;
    auto video_state = vga;
    const auto draw = draw_millennium_dos_f4_ega_rectangle(game, scratch, video_state.checkpoint(),
        prior.game_segment, text, text_segment, video, video_segment, saved);
    if (!draw.accepted || draw.next_instruction != 0x4d6a) { out.error = draw.error; return out; }
    const auto ports = video_state.execute_ega_f4_rectangle(video, prior.generation);
    if (!ports.accepted) { out.error = ports.error; return out; }
    const auto applied = scratch.apply(draw.effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0xb060;
    out.checkpoint.next_target = 0x9dd5;
    memory = std::move(scratch);
    vga = std::move(video_state);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
