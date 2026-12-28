#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $30542 takes the even-flags branch into $305bc. The admitted
// new shuttle's character 0 resolves to selector 0 at $3161c.
// $2d41a sets the planar geometry and $30ace shifts the scratch.
// Unknown source bytes revoke destination ownership in the same transaction.
[[nodiscard]] inline bool advance_deuteros_shuttle_status_eon(
    NativeRuntimeMemory& memory, std::uint32_t record, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18 || read(memory, 0x19d30, 4) != record
        || read(memory, record + 2, 2) != 1 || read(memory, record + 0xc, 1) != 0
        || read(memory, record + 0xf, 1) != 0 || read(memory, 0x13006, 2) != 0)
        return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x30542, 0x3c, "b18446a78fe0b9dc791e405370195eec125c6ed5a95bbcda38d8e96da7a337d0"},
        {0x305bc, 0x22, "e14777c6e3e5a76ab59c46490e82b420ccc836212c8fccac7a8a617163ef202f"},
        {0x3161c, 0x3a, "4adf8ad3d8a5d2f881d21872dd5e00bfa6888e18ba42b70af8ce890f679a43e4"},
        {0x1c3b8, 1, "684888c0ebb17f374298b65ee2807526c066094c701bcc7ebbe1c1095f494fc1"},
        {0x2d41a, 0x1e, "980299e6647ce0b21e09580aca2c5afdb87a7a1fe86e67d9544d90ecd2eeb407"},
        {0x30ace, 0x3a, "9c7b12755c268079837e472451bcfdbcd1150f4413cd1deedd52c1f231a6066e"}})
        if (!matches(memory, at, size, hash)) return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98e, W::byte, 1);
    add(0x1f994, W::longword, 0x40);
    add(0x1f998, W::longword, 0x1e00);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 120; ++row) {
            const auto dest = 0x256c0U + plane * 0x1e00U + row * 64U;
            const auto source = dest + 32U;
            // Read only the original row's right half. Rows and planes do
            // not overlap, and the source is captured before publishing.
            if (const auto bytes = memory.read_linear_range(source, 32)) {
                for (unsigned x = 0; x < 32; ++x) add(dest + x, W::byte, (*bytes)[x]);
            } else {
                unsigned unknown_start = 0;
                bool unknown = false;
                for (unsigned x = 0; x <= 32; ++x) {
                    const auto byte = x < 32 ? memory.read_byte(
                        {NativeRuntimeAddressSpace::linear, std::nullopt, source + x}) : std::nullopt;
                    if (!byte && x < 32) {
                        if (!unknown) { unknown = true; unknown_start = x; }
                    } else {
                        if (unknown) {
                            batch.invalidate_linear_ranges.push_back({dest + unknown_start, x - unknown_start});
                            unknown = false;
                        }
                        if (byte) add(dest + x, W::byte, *byte);
                    }
                }
            }
        }
    return memory.apply(batch).accepted;
}

} // namespace eon
