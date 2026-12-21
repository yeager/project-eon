#pragma once

#include "engine/millennium_amiga_display_finish_prefix.hpp"
#include "engine/millennium_amiga_display_return_prefix.hpp"

namespace eon {

struct MillenniumAmigaDisplayOwnedReturn {
    std::array<std::uint32_t, 12> registers{};
    std::uint32_t next_instruction = 0, next_target = 0, next_sp = 0;
};

// At $494da A7 points at the inner return. The following 48 bytes are
// the MOVEM frame, followed by the outer return. The caller supplies only
// bytes already owned by its stack model.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayOwnedReturn>
millennium_amiga_display_owned_return(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint32_t sp,
    std::span<const std::uint8_t> owned_stack) {
    if (sp > 0xffffc4U || (sp & 1U) || owned_stack.size() != 56)
        return std::nullopt;
    const auto long_at = [&](std::size_t n) {
        return (std::uint32_t(owned_stack[n]) << 24U)
            | (std::uint32_t(owned_stack[n+1]) << 16U)
            | (std::uint32_t(owned_stack[n+2]) << 8U) | owned_stack[n+3];
    };
    const auto inner = long_at(0), outer = long_at(52);
    const auto finish = millennium_amiga_display_finish_prefix(stage, 0x494c8, a3, inner);
    if (!finish || entry != finish->return_instruction) return std::nullopt;
    std::array<std::uint32_t, 12> registers{};
    for (std::size_t i = 0; i < registers.size(); ++i) registers[i] = long_at(4+i*4);
    const auto returned = millennium_amiga_display_return_prefix(stage, entry, inner, outer, registers);
    if (!returned || returned->stack_advance != owned_stack.size()) return std::nullopt;
    return MillenniumAmigaDisplayOwnedReturn{returned->restored_registers,
        returned->next_instruction, returned->next_target, sp + returned->stack_advance};
}

} // namespace eon
