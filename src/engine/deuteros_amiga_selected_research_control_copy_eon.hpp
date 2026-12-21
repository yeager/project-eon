#pragma once

#include "engine/deuteros_amiga_research_status_none_eon.hpp"

namespace eon {
// The selected title workspace is copied from Disk 1 for German and remains
// resident for English. Preserve the three-byte $80 control stream before
// the selected workspace is reused.
[[nodiscard]] inline bool transfer_deuteros_research_zero_control(
    std::uint64_t generation, bool english, const NativeRuntimeMemory& source,
    NativeRuntimeMemory& destination) {
    using namespace deuteros_action_button_detail;
    constexpr auto hash = "c1642c92374a3be5d8837e87b7ad7807fd3846e3cdf422daa5d27a1463504046";
    if (!generation) return false;
    const std::uint32_t resident = english ? 0x1ce7fU : 0x1cf52U;
    if (read(destination, 0x1c582, 2) == resident - 0x1c482U
        && matches(destination, resident, 3, hash)) return true;
    if ((english && read(source, 0x1c5da, 2) != 0x0c33)
        || (!english && read(source, 0x29698, 2) != 0x0d22)) return false;
    const auto word = source.read_linear_range(english ? 0x1c582U : 0x29640U, 2);
    if (!word) return false;
    const auto displacement = static_cast<std::int16_t>(((*word)[0] << 8U) | (*word)[1]);
    const auto target = static_cast<std::uint32_t>(0x1c482 + displacement);
    if (target != (english ? 0x1ce7fU : 0x1cf52U)) return false;
    const auto bytes = source.read_linear_range(english ? target : 0x29540U + target - 0x1c482U, 3);
    if (!bytes || to_hex(sha256(*bytes)) != hash) return false;
    if (destination.read_linear_range(0x1c582, 2) == word
        && destination.read_linear_range(target, 3) == bytes) return true;
    NativeRuntimeEffectBatch batch{"deuteros-research-zero-control-" + std::to_string(generation), true, {}};
    for (std::size_t index = 0; index < word->size(); ++index)
        batch.effects.push_back({index + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c582U + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*word)[index]});
    for (std::size_t index = 0; index < bytes->size(); ++index)
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, target + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[index]});
    return destination.apply(batch).accepted;
}
} // namespace eon
