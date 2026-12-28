#pragma once

#include "engine/deuteros_amiga_callback_action_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_display_dispatch_eon.hpp"

namespace eon {

// The mode-2 dispatch has already updated its cache. Interpret only the
// admitted $ac space stream, stopping before the separate $1ff08 service.
[[nodiscard]] inline std::optional<std::uint32_t> advance_shuttle_display_stream_eon(
    const DeuterosShuttleDisplayDispatchEon& dispatch,
    std::uint32_t display_base,
    NativeRuntimeMemory& memory, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const std::uint32_t stream = language == 0x0c33 ? 0x1d0b5U
        : language == 0x0d22 ? 0x1d1a4U : language == 0x0d0c ? 0x1d18eU : 0U;
    if (identity.empty() || !dispatch.accepted || !dispatch.changed || dispatch.next != 0x20ae2
        || (dispatch.value & 0xffffff00U) != 0x80000000U || dispatch.detail != 0x13
        || read(memory, 0x1be86, 1) != 2 || read(memory, 0x1be88, 4) != dispatch.value
        || read(memory, 0x1be8c, 4) != dispatch.detail || !stream
        || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c5da, 2) != stream - 0x1c482U
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || !display_base
        || display_base > 0x1000000U - 0x7d00U || read(memory, 0x1f168, 4) != display_base
        || (display_base < 0x2ccc0U && display_base + 0x7d00U > 0x256c0U)
        || !matches(memory, 0x20ae2, 0x1e, "d8b9a2decabbc77a49b6f956dbe87569bac1fe3575252b9993a66592f980e000")
        || !matches(memory, 0x20af4, 0x26, "65fc1912b0883950ca0b1bf5da63922dfebd26f9d72177d2486a6dbcd1b9f3df")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(memory, stream, 14, "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f"))
        return std::nullopt;
    const auto row = read(memory, stream + 2, 1), column = read(memory, stream + 1, 1);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto foreground = read(memory, 0x1f96c, 4);
    if (!row || !column || !bg || !foreground || !memory.read_linear_range(*foreground, 8)
        || *row >= 0x31U || *column + 18U > 0x28U) return std::nullopt;
    const auto offset = *row * 0xa0U + *column;
    const auto cursor = (display_base & 0xffff0000U)
        | ((display_base + offset) & 0xffffU);
    if (cursor != display_base + offset || offset + 7U * 0x28U + 18U > 0x1f40U)
        return std::nullopt;
    NativeRuntimeEffectBatch effects{identity, true, {}};
    const auto add = [&effects](std::uint32_t address, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, W::byte, 0);
    add(0x1f974, W::longword, cursor);
    add(0x1f970, W::longword, 0x1f8ec);
    for (unsigned x = 0; x < 18; ++x)
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto at = cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(at, 1)) return std::nullopt;
                add(at, W::byte, (*bg)[plane * 2U + 1U]);
            }
    auto next = memory;
    if (!next.apply(effects).accepted) return std::nullopt;
    const auto finish = next.apply({identity + "-finish", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, W::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!finish.accepted) return std::nullopt;
    memory = std::move(next);
    return 0x1ff08U;
}
} // namespace eon
