#pragma once

#include "engine/deuteros_atari_intro_copy_service.hpp"

namespace eon {

// CPU state supplied by the owner at the copied code's entry point.
struct DeuterosAtariIntroEntryCpu {
    std::uint64_t generation = 0, sequence = 0;
    std::uint16_t sr = 0;
    std::uint32_t supervisor_sp = 0;
};

struct DeuterosAtariIntroEntryResult {
    std::uint64_t generation, sequence;
    std::uint16_t sr, d0_low;
    std::uint32_t user_sp, supervisor_sp, next_address;
};

// Project MOVE SR, BCLR and the conditional supervisor-to-user transition
// through the absolute JMP. No host privilege change or hardware access occurs.
[[nodiscard]] inline std::optional<DeuterosAtariIntroEntryResult>
advance_deuteros_atari_intro_entry(std::span<const std::uint8_t> copied,
    const DeuterosAtariIntroCopyReturn& returned, const DeuterosAtariIntroEntryCpu& cpu,
    std::uint64_t previous_sequence) {
    if (!returned.generation || returned.next_address != 0x1e00 || returned.a1 != 0x3000
        || returned.a0 != 0x71200 || returned.d0 != 0xffff || cpu.generation != returned.generation
        || cpu.sequence <= returned.sequence || cpu.sequence <= previous_sequence
        || (cpu.sr & ~0xa71fU) || !cpu.supervisor_sp || cpu.supervisor_sp > 0xfffffe
        || (cpu.supervisor_sp & 1U) || copied.size() != 0x1200
        || to_hex(sha256(copied)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7"
        || to_hex(sha256(copied.first(0x24))) != "d03e5e3c4ec292660e6506780f01e410db1f47cf27a1f41caec6dbf54d025443")
        return std::nullopt;
    const bool supervisor = (cpu.sr & 0x2000U) != 0;
    const auto d0 = static_cast<std::uint16_t>(cpu.sr & ~0x2000U);
    // BCLR sets Z when the tested bit was already clear. MOVE to SR on
    // the supervisor path restores the other original status bits.
    const auto sr = supervisor ? d0 : static_cast<std::uint16_t>(cpu.sr | 4U);
    return DeuterosAtariIntroEntryResult{cpu.generation, cpu.sequence, sr, d0,
        0x2478, supervisor ? 0x7b000U : cpu.supervisor_sp, 0x1ec4};
}

} // namespace eon
