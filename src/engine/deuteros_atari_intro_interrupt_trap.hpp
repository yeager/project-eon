#pragma once

#include "engine/deuteros_atari_intro_entry_service.hpp"
#include <array>

namespace eon {

struct DeuterosAtariIntroInterruptInput {
    std::uint64_t generation, sequence;
    std::uint32_t long_at_25fc;
    bool low_memory_read_owned, stack_owned;
};

struct DeuterosAtariIntroInterruptTrap {
    std::uint64_t generation, sequence;
    std::uint16_t saved_selector;
    std::uint32_t sp, trap_address, return_address;
    // Big-endian bytes pushed by MOVE.L and MOVE.W.
    std::array<std::uint8_t, 6> stack;
};

// Project the copied entry's low-memory selector and XBIOS Jdisint argument
// pushes. The MFP interrupt state and firmware result remain unmodeled.
[[nodiscard]] inline std::optional<DeuterosAtariIntroInterruptTrap>
prepare_deuteros_atari_intro_interrupt_trap(std::span<const std::uint8_t> copied,
    const DeuterosAtariIntroEntryResult& entry, const DeuterosAtariIntroInterruptInput& input) {
    if (!entry.generation || entry.next_address != 0x1ec4 || entry.user_sp != 0x2478
        || input.generation != entry.generation || input.sequence <= entry.sequence
        || !input.low_memory_read_owned || !input.stack_owned || copied.size() != 0x1200
        || to_hex(sha256(copied.subspan(0xc4, 0x1a))) !=
            "4ecf1f1eea6398111c198a0509e65670325d18f8089eb6111a11fb4f013c01a9")
        return std::nullopt;
    return DeuterosAtariIntroInterruptTrap{input.generation, input.sequence,
        static_cast<std::uint16_t>(input.long_at_25fc), 0x2472, 0x1edc, 0x1ede,
        {0, 0x26, 0, 0, 0x1f, 0xa6}};
}

} // namespace eon
