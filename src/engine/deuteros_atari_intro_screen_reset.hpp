#pragma once

#include "engine/deuteros_atari_intro_interrupt_return.hpp"
#include "engine/deuteros_atari_intro_entry_service.hpp"

namespace eon {

// The unequal interrupt-return branch calls $2600. Its screen clear and
// argument pushes precede XBIOS 5. The caller owns all affected memory.
struct DeuterosAtariIntroResetMemory {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t sp = 0, stack_begin = 0, stack_end = 0;
    std::uint32_t screen_begin = 0, screen_end = 0;
    bool low_long_owned = false, stack_writable = false, screen_writable = false;
};

struct DeuterosAtariIntroScreenReset {
    std::uint64_t generation, sequence;
    std::uint32_t sp, clear_begin, clear_size, next_a0, low_address, low_value;
    std::array<DeuterosAtariIntroStackWrite, 5> stack_writes;
    std::uint16_t trap, selector;
    std::uint32_t trap_address, return_address;
};

// Project only the local stores and XBIOS arguments. The trap return and
// subsequent $2f22 call remain unobserved.
[[nodiscard]] inline std::optional<DeuterosAtariIntroScreenReset>
prepare_deuteros_atari_intro_screen_reset(std::span<const std::uint8_t> copied,
    const DeuterosAtariIntroInterruptBranch& branch, const DeuterosAtariIntroResetMemory& memory) {
    constexpr std::uint32_t screen = 0x71100, size = 0x7d00;
    if (!branch.generation || branch.matched || branch.next_address != 0x1eea
        || memory.generation != branch.generation || memory.sequence <= branch.sequence
        || !memory.low_long_owned || !memory.stack_writable || !memory.screen_writable
        || memory.sp != 0x2472 || memory.stack_begin > memory.sp - 16U
        || memory.stack_end < memory.sp || memory.screen_begin > screen
        || memory.screen_end < screen + size || memory.screen_end > 0x1000000U
        || copied.size() != 0x1200
        || to_hex(sha256(copied)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7")
        return std::nullopt;
    DeuterosAtariIntroScreenReset out{memory.generation, memory.sequence, memory.sp,
        screen, size, screen + size, 0x25f4, screen, {}, 14, 5, 0x2624, 0x2626};
    std::size_t n = 0;
    const auto push = [&](std::uint32_t value, std::uint8_t width) {
        out.sp -= width;
        out.stack_writes[n++] = {out.sp, value, width};
    };
    push(0x1eee, 4); // BSR return
    push(0xffff, 2);
    push(screen, 4);
    push(screen, 4);
    push(5, 2);
    return out;
}

} // namespace eon
