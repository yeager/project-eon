#pragma once

#include "engine/deuteros_amiga_shuttle_glyph_stage_eon.hpp"
#include <array>

namespace eon {

// Model the bounded $41f32 glyph call, including its scratch and planar
// destination. The caller owns the source, display pointer and destination.
[[nodiscard]] inline bool draw_deuteros_shuttle_glyph_eon(
    NativeRuntimeMemory& memory, std::uint16_t glyph, std::uint16_t x,
    std::uint16_t y, const std::string& identity) {
    if (glyph > 2 || x > 288 || y > 188 || identity.empty()) return false;
    const auto entry = memory.read_linear_range(0x41f32, 0x74);
    const auto compositor = memory.read_linear_range(0x41eb0, 0x82);
    const auto pointer = memory.read_linear_range(0x1f168, 4);
    const auto matches = [](const auto& data, const char* hash) {
        return data && to_hex(sha256(*data)) == hash;
    };
    if (!matches(entry, "9671baf9755f842990f28326cc8ba55a73cbebf8fc9e12fbedf1a5ebd51bd480")
        || !matches(compositor, "96e344839df3e0fc7b2106541b7fea45de269e0c14e5d592a4ad3debbfe7448f")
        || !pointer) return false;
    std::uint32_t display = 0;
    for (auto byte : *pointer) display = (display << 8U) | byte;
    // Keep the destination separate from the source and scratch windows.
    if (display < 0x70000U || display > 0x1000000U - 0x7d00U
        || !memory.read_linear_range(display, 0x7d00)) return false;
    auto next = memory;
    if (!stage_deuteros_shuttle_glyph_eon(next, glyph, identity + "-stage")) return false;
    const unsigned shift = x & 15U;
    NativeRuntimeEffectBatch effects{identity + "-draw", true, {}};
    const auto add = [&effects](std::uint32_t at, std::uint8_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned row = 0; row < 12; ++row) {
        std::array<std::array<std::uint8_t, 4>, 4> planes{};
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto at = 0x256c0U + plane * 0x1f40U + row * 40U;
            const auto bytes = next.read_linear_range(at, shift ? 2 : 4);
            if (!bytes) return false;
            const auto word = (static_cast<std::uint32_t>((*bytes)[0]) << 24U)
                | (static_cast<std::uint32_t>((*bytes)[1]) << 16U);
            const auto shifted = word >> shift;
            for (unsigned i = 0; i < 4; ++i)
                planes[plane][i] = shift
                    ? static_cast<std::uint8_t>(shifted >> (24U - 8U * i)) : (*bytes)[i];
            if (shift) for (unsigned i = 0; i < 4; ++i) add(at + i, planes[plane][i]);
        }
        for (unsigned col = 0; col < 4; ++col) {
            std::uint8_t mask = 0;
            for (unsigned plane = 0; plane < 4; ++plane) mask |= planes[plane][col];
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto at = display + plane * 0x1f40U + (y + row) * 40U + (x / 16U) * 2U + col;
                const auto old = next.read_linear_range(at, 1);
                if (!old) return false;
                add(at, static_cast<std::uint8_t>(((*old)[0] & ~mask) | planes[plane][col]));
            }
        }
    }
    if (!next.apply(effects).accepted) return false;
    memory = std::move(next);
    return true;
}

} // namespace eon
