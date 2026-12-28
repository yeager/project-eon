#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <stdexcept>
#include <string>

namespace eon {

// The nonnegative Fopen route calls the same Fread helper three times,
// then Fclose and RTS. This policy admits only the exact Equinox source
// and the observed caller frame. The source remains read-only.
struct MillenniumAtariPostConfigReadPlan {
    NativeRuntimeEffectBatch effects;
    std::uint32_t header_value = 0;
    std::uint32_t final_read_bytes = 0;
    std::uint32_t return_pc = 0;
    std::uint32_t return_a7 = 0;
};

[[nodiscard]] inline MillenniumAtariPostConfigReadPlan plan_millennium_atari_post_config_read(
    std::span<const std::uint8_t> module, std::span<const std::uint8_t> payload,
    const NativeRuntimeMemory& memory, std::string id) {
    const auto fail = []() -> void {
        throw std::runtime_error("MILL22B.INF post-config read source or caller is unowned");
    };
    if (id.empty() || module.size() != 84720U || payload.size() != 302892U
        || to_hex(sha256(module)) != "e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9"
        || to_hex(sha256(payload)) != "9aeb6aafceab228521725ffe687cd3d95406d7f272bca77f855ebb600664b2af")
        fail();
    struct Span { std::uint32_t address; std::size_t size; const char* hash; };
    constexpr std::array<Span, 3> code{{
        {0x2343a, 0x3e, "1f7c7b2d49cf980cffdf56e2b9b72091277f53a67eb3ca0843a0938c7d3fb3d5"},
        {0x12004, 0x1a, "3ede8eef077717d19dfbd7141877a0efd59c0e7da6e7974b73d6fba417bbd430"},
        {0x12038, 0x12, "c8031fadc2f54b780a13462edae8c745e6561a96e3d48a7f350216092d5268d9"},
    }};
    for (const auto& range : code) {
        const auto offset = static_cast<std::size_t>(range.address - 0x11e00U);
        const auto source = module.subspan(offset, range.size);
        const auto loaded = memory.read_linear_range(range.address, range.size);
        if (to_hex(sha256(source)) != range.hash || !loaded
            || !std::equal(source.begin(), source.end(), loaded->begin())) fail();
    }
    const auto read_long = [&](std::uint32_t address) -> std::uint32_t {
        const auto bytes = memory.read_linear_range(address, 4);
        if (!bytes) { fail(); return 0; }
        return (std::uint32_t((*bytes)[0]) << 24U) | (std::uint32_t((*bytes)[1]) << 16U)
            | (std::uint32_t((*bytes)[2]) << 8U) | (*bytes)[3];
    };
    const auto handle = memory.read_linear_range(0x12056U, 2);
    if (!handle || (*handle)[0] != 0 || (*handle)[1] != 2
        || read_long(0x12430U) != 0x2d226U || read_long(0x12434U) != 0x2d4a6U
        || read_long(0x1cad6U) != 0x1c6beU) fail();
    const auto header = (std::uint32_t(payload[0]) << 24U) | (std::uint32_t(payload[1]) << 16U)
        | (std::uint32_t(payload[2]) << 8U) | payload[3];
    // $2345e reads the first longword as the third Fread count.
    if (header != payload.size() - 4U - 0x280U || (header & 3U) != 0U) fail();
    NativeRuntimeEffectBatch batch{std::move(id), true, {}};
    batch.effects.reserve(payload.size() / 4U + 3U);
    const auto append = [&](std::uint32_t address, std::uint32_t value,
                            MemoryTransferElementWidth width) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto payload_long = [&](std::size_t offset) {
        return (std::uint32_t(payload[offset]) << 24U) | (std::uint32_t(payload[offset + 1U]) << 16U)
            | (std::uint32_t(payload[offset + 2U]) << 8U) | payload[offset + 3U];
    };
    append(0x23008U, header, MemoryTransferElementWidth::longword);
    for (std::size_t offset = 4; offset < payload.size(); offset += 4U)
        append(0x2d226U + static_cast<std::uint32_t>(offset - 4U), payload_long(offset),
            MemoryTransferElementWidth::longword);
    // Last helper call leaves its Fclose frame below the caller's RTS frame.
    append(0x1caceU, 0x003eU, MemoryTransferElementWidth::word);
    append(0x1cad0U, 2U, MemoryTransferElementWidth::word);
    append(0x1cad2U, 0x23476U, MemoryTransferElementWidth::longword);
    return {std::move(batch), header, header, 0x1c6beU, 0x1cadaU};
}

} // namespace eon
