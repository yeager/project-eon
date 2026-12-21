#pragma once

#include "engine/millennium_dos_research_screen.hpp"

namespace eon {

struct MillenniumDosResearchScreenSaveReceipt {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    MillenniumDosResearchSavedScreen saved;
    std::string sha256;
};

// Service only the $b05d → $4d2c → $4b70 screen-copy portion. The
// remaining $4d2c drawing and its return to $b060 are separate operations.
[[nodiscard]] inline MillenniumDosResearchScreenSaveReceipt save_millennium_dos_research_screen_live(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> video,
    const MillenniumDosPostGxSequenceCheckpoint& prior, NativeRuntimeMemory& memory,
    MillenniumDosVirtualVgaEonCompatibilityService& vga) {
    MillenniumDosResearchScreenSaveReceipt out;
    out.error = "Research screen save requires the owned object entry";
    if (prior.next_instruction != 0xb060 || prior.next_target != 0x4d2c) return out;
    auto scratch = memory;
    auto video_state = vga;
    const auto save = save_millennium_dos_research_screen(game, scratch, video_state.checkpoint(), prior);
    if (!save.operation.accepted) { out.error = save.operation.error; return out; }
    const auto ports = video_state.execute_ega_f4_screen_save(video, prior.generation);
    if (!ports.accepted) { out.error = ports.error; return out; }
    const auto applied = scratch.apply(save.operation.effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    std::vector<std::uint8_t> bytes;
    bytes.reserve(0xbe00);
    for (unsigned i = 0; i < 0xbe00U; ++i) {
        const auto value = scratch.read_dos_owned_byte(save.saved.segment,
            static_cast<std::uint16_t>(save.saved.offset + i));
        if (!value) return out;
        bytes.push_back(*value);
    }
    out.sha256 = to_hex(sha256(bytes));
    out.saved = save.saved;
    out.checkpoint = prior;
    out.checkpoint.next_instruction = save.operation.next_instruction;
    out.checkpoint.next_target = 0;
    memory = std::move(scratch);
    vga = std::move(video_state);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
