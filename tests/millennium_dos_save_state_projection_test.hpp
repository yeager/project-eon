#pragma once

#include "engine/millennium_dos_save_state_projection.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_state_projection(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-state-projection-fixture", true, {}};
    const auto put = [&](unsigned offset, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc875U, 0x10U}, {0xc8f2U, 0x2aU},
            {0xc69fU, 0x0aU}, {0xc6b6U, 0x0dU}, {0xc6ccU, 9U},
            {0xc8a9U, 0x25U}, {0xc829U, 0x13U}, {0xc83cU, 0x16U}, {0xc8ceU, 0x24U},
            {0xc814U, 0x15U}, {0xc85bU, 0x11U}})
        for (unsigned j = 0; j < size; ++j) put(start + j, game[start + j - 0x100U]);
    const auto bytes = save.serialized_bytes();
    put(0x112, 0x20); put(0x113, 0); put(0x114, 0x00); put(0x115, 0x40);
    for (unsigned i = 0; i < 38; ++i) {
        const auto row = save.state_record(i);
        const unsigned at = 0x2aa6U + 0x1cU * i;
        for (const auto& [offset, value] : {std::pair{0U, row.runtime_offset_0},
                {4U, row.runtime_offset_4}, {6U, row.runtime_offset_6}, {8U, row.runtime_offset_8}}) {
            put(at + offset, static_cast<std::uint8_t>(value));
            put(at + offset + 1U, static_cast<std::uint8_t>(value >> 8U));
        }
        const unsigned src = 0x212bU + 4U * i, dst = 0x5dd2U + 0x0cU * i;
        put(dst, bytes[src]); put(dst + 1U, bytes[src + 1U]);
        put(dst + 6U, bytes[src + 2U]); put(dst + 8U, bytes[src + 3U]);
    }
    for (const auto block : millennium_dos_save_direct_blocks)
        for (unsigned j = 0; j < block.size; ++j) put(block.runtime_offset + j, bytes[block.file_offset + j]);
    for (unsigned i = 0; i < 0x117U; ++i)
        if (i != 3) put(0xda02U + i, bytes[2U + i]);
    for (unsigned i = 0; i < 5; ++i) {
        put(0x27feU + 4U * i, bytes[0x2099U + 4U * i]);
        put(0x27ffU + 4U * i, bytes[0x209aU + 4U * i]);
    }
    // The following live pointer is outside the five restored words.
    put(0x2810, 0xa6); put(0x2811, 0x2a); put(0x2812, 0x27); put(0x2813, 0);
    assert(!restore_millennium_dos_save_projection(save, memory, 0x3000, game));
    assert(memory.apply(seed).accepted);
    NativeRuntimeEffectBatch far_seed{"save-projection-far-fixture", true, {}};
    for (unsigned i = 0; i < 0xa50U; ++i)
        far_seed.effects.push_back({far_seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x4000, 0x20U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, bytes[0x14cU + i]});
    assert(!restore_millennium_dos_save_projection(save, memory, 0x3000, game));
    assert(memory.apply(far_seed).accepted);
    auto changed = std::vector<std::uint8_t>(bytes.begin(), bytes.end());
    changed[0x245e] ^= 0xff; changed[0x212b] ^= 0xff; changed[0x2094] ^= 0xff; changed[0x14c] ^= 0xff;
    changed[2] ^= 0xff; changed[0x2099] ^= 0xff;
    const MillenniumDosSaveSession changed_save(changed);
    assert(restore_millennium_dos_save_projection(changed_save, memory, 0x3000, game));
    constexpr std::array<std::uint8_t, 4> pointer{0xa6, 0x2a, 0x27, 0};
    for (unsigned i = 0; i < 4; ++i)
        assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0x2810U + i))
            == pointer[i]);
    const auto captured = capture_millennium_dos_save_projection(changed_save, memory, 0x3000, game);
    assert(captured && *captured == changed);
    assert(restore_millennium_dos_save_projection(save, memory, 0x3000, game));
    const auto restored = capture_millennium_dos_save_projection(save, memory, 0x3000, game);
    assert(restored && std::equal(restored->begin(), restored->end(), bytes.begin()));
}
} // namespace eon::test
