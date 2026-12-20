#pragma once

#include "engine/millennium_dos_save_loader_post_close.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_loader_post_close(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-post-close-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc91cU, 0x3cU}, {0x596U, 0x11U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    put(0xda00, 7); put(0xda01, 0); put(0xda43, 0x44); put(0xda44, 0);
    for (unsigned row : {2U, 4U, 5U}) put(0x2aa7U + row * 0x1cU, 0xee);
    assert(memory.apply(seed).accepted);
    const auto before = memory.checksum();
    assert(!restore_millennium_dos_save_loader_post_close(memory, 0x3000, game, std::nullopt));
    assert(!restore_millennium_dos_save_loader_post_close(memory, 0x3000, game, 8));
    assert(!restore_millennium_dos_save_loader_post_close(memory, 0x3000, game, 7));
    assert(memory.checksum() == before);
    const auto write_byte = [&](unsigned at, std::uint8_t value) {
        NativeRuntimeEffectBatch batch{"save-post-close-fixture-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
              MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value}}};
        assert(memory.apply(batch).accepted);
    };
    write_byte(0x2aa7U + 6U * 0x1cU, 0xee);
    for (std::uint8_t flags : {std::uint8_t{0}, std::uint8_t{0x40}, std::uint8_t{4}, std::uint8_t{0x44}}) {
        write_byte(0xda43, flags);
        for (unsigned row : {2U, 4U, 5U, 6U}) write_byte(0x2aa7U + row * 0x1cU, 0xee);
        assert(restore_millennium_dos_save_loader_post_close(memory, 0x3000, game, 7));
        for (const auto& [row, value] : {std::pair{2U, 1U}, {4U, 3U}, {5U, 0x86U}, {6U, 0x86U}}) {
            const bool enabled = row == 2 ? (flags & 0x40U) != 0 : (flags & 4U) != 0;
            assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0x2aa7U + row * 0x1cU))
                == (enabled ? value : 0xeeU));
        }
    }
}
} // namespace eon::test
