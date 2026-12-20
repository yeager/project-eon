#pragma once

#include "data/deuteros_atari_boot.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// Explicit caller-owned values after Setscreen returns. The static disk does
// not establish the previous palette or physical screen pointer.
struct DeuterosAtariDisplayReturnInputs {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint16_t palette_first = 0;
    std::uint16_t palette_last = 0;
    std::uint32_t screen_pointer = 0;
    bool setscreen_returned = false;
};

enum class DeuterosAtariDisplayWriteSpace { absolute, state1_relative };
struct DeuterosAtariDisplayWrite {
    DeuterosAtariDisplayWriteSpace space;
    std::uint32_t address;
    std::uint8_t width;
    std::uint32_t value;
};

struct DeuterosAtariDisplayReturnEffects {
    std::uint64_t generation;
    std::uint64_t sequence;
    // Ordered writes only. State-relative addresses refer to the admitted
    // state-1 load destination, not a host or hardware address.
    std::array<DeuterosAtariDisplayWrite, 6> writes;
    std::uint32_t next_relative_offset;
};

// Admit the straight-line post-trap instructions only. No trap, hardware
// write, table traversal, or inferred return is performed here. The caller
// must supply actual owned state and a fresh sequence after the return.
[[nodiscard]] std::optional<DeuterosAtariDisplayReturnEffects>
deuteros_atari_display_return_effects(std::span<const std::uint8_t> state1_bytes,
    const DeuterosAtariRawRangeLoadPlan& state1,
    const DeuterosAtariDisplayReturnInputs& inputs,
    std::uint64_t generation, std::uint64_t previous_sequence);

} // namespace eon
