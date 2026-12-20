#pragma once

#include "data/deuteros_atari_boot.hpp"
#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// The caller must own the return from the preceding character-output loop
// and GEMDOS call. This receipt does not assert an original TOS observation.
struct DeuterosAtariState1ChecksumEntry {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t relative_offset = 0;
    bool preceding_service_returned = false;
};

struct DeuterosAtariState1ChecksumResult {
    std::uint64_t generation;
    std::uint64_t sequence;
    std::uint32_t checksum;
    std::uint32_t next_relative_offset;
    bool matched;
};

// DBRA performs $43b additions. The data may be modified by the caller's
// owned runtime state; the instruction stream must still match the source.
[[nodiscard]] inline std::optional<DeuterosAtariState1ChecksumResult>
advance_deuteros_atari_state1_checksum(std::span<const std::uint8_t> state,
    const DeuterosAtariRawRangeLoadPlan& plan, const DeuterosAtariState1ChecksumEntry& entry,
    std::uint64_t generation, std::uint64_t previous_sequence) {
    constexpr std::size_t code = 0x48a20, code_size = 0x22, data = 0x48006, count = 0x43b;
    if (!generation || entry.generation != generation || entry.sequence <= previous_sequence
        || entry.relative_offset != code || !entry.preceding_service_returned
        || plan.source_offset != 0x55800 || plan.destination != 0xb000
        || plan.byte_count != 0x5e400 || state.size() != plan.byte_count
        || code + code_size > state.size() || data + count > state.size()
        || to_hex(sha256(state.subspan(code, code_size)))
            != "d4716f5cf794a111ee40728174c9455f0bd1ac371f58ba920491330e22bdb59e")
        return std::nullopt;
    std::uint32_t value = 0x22225555U;
    for (const auto byte : state.subspan(data, count)) {
        value = (value & 0xffffff00U) | ((value + byte) & 0xffU);
        value = (value << 8U) | (value >> 24U);
    }
    const bool matched = value == 0x7ae26af7U;
    return DeuterosAtariState1ChecksumResult{generation, entry.sequence, value,
        matched ? 0x48a42U : 0x48a5aU, matched};
}

} // namespace eon
