#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $393a0 shifts 88 bytes down by eight, appends the command header,
// formats the aggregate in that header and marks the display dirty.
[[nodiscard]] inline bool prepare_deuteros_amiga_display(NativeRuntimeMemory& memory, std::string& error) {
    using namespace deuteros_action_button_detail;
    const auto sprite = memory.read_linear_range(0x1c2e2, 88);
    const auto header = memory.read_linear_range(0x39396, 8);
    const auto aggregate = read(memory, 0x1378e, 4);
    if (!sprite || !header || !aggregate || *aggregate > 655359999U
        || !matches(memory, 0x393a0, 0x60, "469c88edc6e726b41433ddeaa37a796ccc067cb2927af3f5c33a1501d9836dcc")) {
        error = "Deuteros display preparation lacks its owned source or data";
        return false;
    }
    auto output = *sprite;
    output.insert(output.end(), header->begin(), header->end());
    const auto formatted = ((*aggregate / 10000U) % 10U) * 100U + (*aggregate % 10000U) / 100U;
    output[90] = static_cast<std::uint8_t>(formatted >> 8U);
    output[91] = static_cast<std::uint8_t>(formatted & 0xffU);
    NativeRuntimeEffectBatch batch{"deuteros-display-prepare-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned i = 0; i < output.size(); ++i) add(0x1c2daU + i, output[i]);
    add(0x3939e, 1);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { error = applied.error; return false; }
    return true;
}

} // namespace eon
