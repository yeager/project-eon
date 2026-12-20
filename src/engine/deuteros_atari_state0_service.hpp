#pragma once

#include "data/deuteros_atari_boot.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// Explicit Eon policy outcomes, never original TOS observations. The
// caller elects to preserve the copied selector across Supexec and to
// satisfy the four bounded reads from the verified read-only disk.
struct DeuterosAtariState0Policy {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    bool preserve_selector_across_supexec = false;
    bool allow_direct_verified_reads = false;
};

struct DeuterosAtariState0Transition {
    std::uint64_t generation;
    std::uint64_t sequence;
    std::uint16_t selected_word;
    std::uint32_t vector_address;
    std::uint32_t destination;
    std::uint32_t byte_count;
    std::uint32_t return_target;
    std::uint32_t reentry_stack;
    std::uint32_t reentry_dispatcher;
    std::size_t completed_reads;
    // Stops at reentry. No further Supexec return or state change is implied.
};

[[nodiscard]] std::optional<DeuterosAtariState0Transition>
advance_deuteros_atari_state0(std::span<const std::uint8_t> disk_image,
    const DeuterosAtariState0Policy& policy, std::uint64_t generation,
    std::uint64_t previous_sequence);

} // namespace eon
