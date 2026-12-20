#pragma once

#include "engine/millennium_dos_post_gx_mcga_video_workspace_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

// Symbolic near-call frame. Create at the admitted first startup CALL, retain
// across the game comparison and the MCGA interrupt wrapper, then consume
// after its return. No historical stack bytes or numeric SP are asserted.
class MillenniumDosPostGxMcgaStartupCallerFrame final {
public:
    [[nodiscard]] static MillenniumDosPostGxMcgaStartupCallerFrame enter(
        std::span<const std::uint8_t> game, std::uint64_t generation,
        std::uint16_t game_segment, const NativeRuntimeMemory& memory) {
        if (!generation || !game_segment || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
            throw std::runtime_error("MCGA startup caller lacks admitted game");
        const auto match = [&](std::uint16_t address, unsigned size) {
            for (unsigned i = 0; i < size; ++i)
                if (memory.read_dos_owned_byte(game_segment, static_cast<std::uint16_t>(address + i))
                    != game[address - 0x100U + i])
                    throw std::runtime_error("MCGA startup caller code is not owned");
        };
        match(0xd3a0, 9);
        match(0x5b82, 0x13);
        match(0xd515, 0x24);
        // The near CALL at $d3a3 pushes $d3a6. The comparison's JMP
        // at $5b91 and the selected-one branch at $d533 preserve that frame.
        return {generation, game_segment};
    }

    [[nodiscard]] std::uint16_t resume(const MillenniumDosPostGxEgaReturnCheckpoint& comparison,
        const MillenniumDosPostGxMcgaInterruptReturn& returned) const {
        const auto& w = returned.checkpoint;
        if (comparison.generation != generation_ || comparison.game_segment != segment_
            || !comparison.eon_owned || comparison.original_execution_observed
            || !comparison.value_changed || comparison.ax != 1 || comparison.next_instruction != 0xd52c
            || w.generation != generation_ || w.game_segment != segment_
            || w.next_address != 0xd52b || !returned.wrapper_registers_restored || !returned.flags_restored)
            throw std::runtime_error("MCGA startup return lacks its owned caller frame");
        return 0xd3a6;
    }
private:
    MillenniumDosPostGxMcgaStartupCallerFrame(std::uint64_t generation, std::uint16_t segment)
        : generation_(generation), segment_(segment) {}
    std::uint64_t generation_;
    std::uint16_t segment_;
};

} // namespace eon
