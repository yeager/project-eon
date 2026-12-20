#pragma once

#include "engine/deuteros_atari_intro_checksum.hpp"
#include "engine/deuteros_atari_virtual_display.hpp"
#include "data/sha256.hpp"

namespace eon {

// Explicit Eon-owned delivery of the GEMDOS selector-7 return. The source
// does not establish that the keyboard service returned or its D0 value.
struct DeuterosAtariIntroKeyReturn {
    std::uint64_t generation = 0, sequence = 0;
    std::uint16_t selector = 0;
    bool returned = false;
};

struct DeuterosAtariIntroRestore {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t stop_before_relative_offset = 0;
    // The following JSR uses the longword at $47a. It remains unowned.
    bool eon_policy = false, original_execution_observed = false;
};

struct DeuterosAtariIntroRestoreState {
    DeuterosAtariVirtualDisplay display;
    bool restored = false;
};

// Restore only the two source-saved palette words after the verified
// checksum branch and explicit keyboard return. Stop before JSR (A0);
// no OS vector or historical return is inferred.
[[nodiscard]] inline std::optional<DeuterosAtariIntroRestore>
restore_deuteros_atari_intro_palette(std::span<const std::uint8_t> bytes,
    const DeuterosAtariRawRangeLoadPlan& plan, const DeuterosAtariIntroKeyReturn& key,
    DeuterosAtariIntroRestoreState& state) {
    auto& display = state.display;
    if (state.restored || !display.eon_policy || !display.post_return || !display.generation
        || key.generation != display.generation || key.sequence <= display.sequence
        || !key.returned || key.selector != 7 || display.resolution != 0
        || display.post_return->generation != display.generation
        || display.post_return->sequence != display.sequence
        || display.post_return->writes[1].space != DeuterosAtariDisplayWriteSpace::state1_relative
        || display.post_return->writes[2].space != DeuterosAtariDisplayWriteSpace::state1_relative
        || display.post_return->writes[1].width != 2 || display.post_return->writes[2].width != 2
        || display.post_return->writes[1].address != 0x48a56
        || display.post_return->writes[2].address != 0x48a58
        || display.palette[0] != 0x777 || display.palette[15] != 0
        || bytes.size() < 0x48a54
        || to_hex(sha256(bytes.subspan(0x48a18, 8))) !=
            "fec620968d2ec9ad9f0b9574129f065ba2ef159a88bea060fc48e5f3831c1887"
        || to_hex(sha256(bytes.subspan(0x48a42, 0xe))) !=
            "839cefdcd6a610f7e57efb83f9d636533dbfc3b782b490b48180590b84eb35fa")
        return std::nullopt;
    const auto checksum = inspect_deuteros_atari_intro_checksum(bytes, plan);
    if (!checksum || !checksum->matches() || checksum->next_relative_offset != 0x48a42)
        return std::nullopt;
    const auto first = display.post_return->writes[1].value;
    const auto last = display.post_return->writes[2].value;
    if ((first | last) & 0xf888U || first > 0xffffU || last > 0xffffU) return std::nullopt;
    display.palette[0] = static_cast<std::uint16_t>(first);
    display.palette[15] = static_cast<std::uint16_t>(last);
    display.sequence = key.sequence;
    // Prevent replay of the same restoration, including with a fresh ID.
    state.restored = true;
    return DeuterosAtariIntroRestore{key.generation, key.sequence, 0x48a52, true, false};
}

} // namespace eon
