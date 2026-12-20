#pragma once

#include "engine/deuteros_atari_intro_interrupt_trap.hpp"

namespace eon {

// Explicit caller-owned firmware return and low-memory read. No MFP state
// change or firmware result is inferred by this local branch projection.
struct DeuterosAtariIntroInterruptReturn {
    std::uint64_t generation, sequence;
    std::uint32_t post_trap_pc, long_at_25f4;
    bool returned, low_memory_read_owned;
};

struct DeuterosAtariIntroInterruptBranch {
    std::uint64_t generation, sequence;
    std::uint32_t next_address;
    bool matched;
};

[[nodiscard]] inline std::optional<DeuterosAtariIntroInterruptBranch>
advance_deuteros_atari_intro_interrupt_branch(std::span<const std::uint8_t> copied,
    const DeuterosAtariIntroInterruptTrap& trap, const DeuterosAtariIntroInterruptReturn& receipt) {
    if (!trap.generation || trap.trap_address != 0x1edc || trap.return_address != 0x1ede
        || receipt.generation != trap.generation || receipt.sequence <= trap.sequence
        || !receipt.returned || !receipt.low_memory_read_owned || receipt.post_trap_pc != 0x1ede
        || copied.size() != 0x1200
        || to_hex(sha256(copied)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7"
        || to_hex(sha256(copied.subspan(0xde, 0x14))) !=
            "ed326a1d22a28ce5646b242c947c5120cb0855d6d05080e35ce398d48d459f56")
        return std::nullopt;
    const bool matched = receipt.long_at_25f4 == 0x71100;
    return DeuterosAtariIntroInterruptBranch{receipt.generation, receipt.sequence,
        matched ? 0x1ef2U : 0x1eeaU, matched};
}

} // namespace eon
