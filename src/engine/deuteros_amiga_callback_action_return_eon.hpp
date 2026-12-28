#pragma once

#include "engine/deuteros_amiga_callback_action_resume_eon.hpp"

#include <array>
#include <tuple>

namespace eon {

struct DeuterosAmigaActionReturnEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stream_address = 0, cursor = 0, stop_before_address = 0;
    std::uint16_t blank_count = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaActionReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionReturnEonCheckpoint checkpoint;
};

// $20aa6 selects a bounded stream of cursor, colour and repeated-space
// commands. The nonzero mode has an additional state-dependent call.
[[nodiscard]] inline DeuterosAmigaActionReturnEonResult
advance_deuteros_amiga_action_return(const DeuterosAmigaActionResumeEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionReturnEonResult result;
    const auto offset = read(memory, 0x1c5da, 2);
    const bool english = offset == std::optional<std::uint32_t>{0x0c33};
    const std::uint32_t stream_address = english ? 0x1d0b5U
        : offset == std::optional<std::uint32_t>{0x0d22} ? 0x1d1a4U
        : offset == std::optional<std::uint32_t>{0x0d0c} ? 0x1d18eU : 0U;
    const auto mode = read(memory, 0x1be86, 1);
    if (!stream_address || !previous.eon_applied || !previous.generation || !previous.host_event_count
        || previous.generation != graphics.generation || previous.stop_before_address != 0x22390
        || read(memory, 0x222be, 1) != 0 || !mode || *mode > 1
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(memory, stream_address, 14, "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f")) {
        const auto describe = [](const std::optional<std::uint32_t> value) {
            return value ? std::to_string(*value) : std::string("unowned");
        };
        result.error = "Deuteros action return lacks owned code, stream or display: "
            "generation=" + std::to_string(previous.generation)
            + " graphics=" + std::to_string(graphics.generation)
            + " stop=" + std::to_string(previous.stop_before_address)
            + " gate=" + describe(read(memory, 0x222be, 1))
            + " mode=" + describe(read(memory, 0x1be86, 1))
            + " table=" + describe(read(memory, 0x1f97c, 4))
            + " text_mode=" + describe(read(memory, 0x1f98e, 1))
            + " font=" + describe(read(memory, 0x1f99c, 4))
            + " stride=" + describe(read(memory, 0x1f9a0, 4))
            + " display=" + describe(read(memory, 0x1f168, 4))
            + " expected_display=" + std::to_string(graphics.display_base);
        const std::array<std::tuple<std::uint32_t, std::size_t, std::string_view>, 12> code{{
            {0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d"},
            {0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af"},
            {0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"},
            {0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e"},
            {0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"},
            {0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"},
            {0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3"},
            {0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e"},
            {0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"},
            {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
            {0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc"},
            {stream_address, 14, "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f"},
        }};
        for (const auto& [address, size, hash] : code) {
            if (matches(memory, address, size, hash)) continue;
            const auto bytes = memory.read_linear_range(address, size);
            result.error += " hash=" + std::to_string(address) + ":"
                + (bytes ? to_hex(sha256(*bytes)) : std::string("unowned"));
        }
        return result;
    }
    std::uint32_t mode_value = 0, mode_detail = 0;
    if (*mode) {
        const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
        const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
        if (!value || !detail || !cached_value || !cached_detail
            || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
            || !matches(memory, 0x20b20, 0x1c, "ed9908e32c220dad14925e5ffd9db8d26698dbd8cd741c80abc55b814764e632")
            || !matches(memory, 0x20b3c, 0x24, "c332126a7a908b61e160d3c28a7991b3e00acc64537bc7686b8874ec165ebc05")) {
            result.error = "Deuteros nonzero action mode lacks owned state or code";
            return result;
        }
        // $20b20 dispatches mode 1 to $20b3c. The high bit selects
        // $1ff08 after the first stream returns.
        mode_value = 0x80000000U | *value;
        mode_detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
        if (*cached_value == mode_value && *cached_detail == mode_detail) {
            result.error = "Deuteros unchanged action mode has no admitted stream";
            return result;
        }
    }
    const auto row = read(memory, stream_address + 2U, 1), column = read(memory, stream_address + 1U, 1);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto foreground = read(memory, 0x1f96c, 4);
    if (!row || !column || !bg || !foreground || !memory.read_linear_range(*foreground, 8)
        || *row >= 0x31U || *column + 18U > 0x28U) {
        result.error = "Deuteros action return cursor or colour is unowned";
        return result;
    }
    const auto offset_bytes = *row * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset_bytes) & 0xffffU);
    if (cursor != graphics.display_base + offset_bytes || offset_bytes + 7U * 0x28U + 18U > 0x1f40U) {
        result.error = "Deuteros action return exceeds its owned display";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-action-return-"
        + std::to_string(previous.generation) + "-" + std::to_string(previous.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    for (std::uint32_t column_index = 0; column_index < 18; ++column_index)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + column_index + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros action return pixels are unowned";
                    return result;
                }
                add(address, MemoryTransferElementWidth::byte, (*bg)[plane * 2U + 1U]);
            }
    auto next = memory;
    if (*mode) {
        const auto cached = next.apply({effects.id + "-mode", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, mode_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, mode_detail}}});
        if (!cached.accepted) { result.error = cached.error; return result; }
    }
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    const auto advanced = next.apply({effects.id + "-advance", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor + 18U}}});
    if (!advanced.accepted) { result.error = advanced.error; return result; }
    const auto final = next.apply({effects.id + "-final", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!final.accepted) { result.error = final.error; return result; }
    memory = std::move(next);
    result.checkpoint = {previous.generation, previous.host_event_count, stream_address,
        cursor, *mode ? 0x1ff08U : 0x1f3e0U, 18, true, false};
    result.accepted = true;
    return result;
}
} // namespace eon
