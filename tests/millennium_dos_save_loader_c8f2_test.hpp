#pragma once

#include "engine/millennium_dos_save_loader_c8f2.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_loader_c8f2(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-c8f2-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc8f2U, 0x2aU}, {0xc6b6U, 0x0dU},
            {0xc6ccU, 9U}, {0xc685U, 0x0cU}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    for (unsigned i = 0; i < 0x98U; ++i) put(0xc56cU + i, static_cast<std::uint8_t>(i ^ 0xa5U));
    for (unsigned row = 0; row < 38; ++row)
        for (unsigned i = 0; i < 0x1cU; ++i)
            if (row != 37 || i != 9) put(0x2aa6U + row * 0x1cU + i, 0xee);
    assert(memory.apply(seed).accepted);
    const auto before = memory.checksum();
    assert(!restore_millennium_dos_save_loader_c8f2(save, memory, 0x3000, game, true));
    assert(memory.checksum() == before);
    NativeRuntimeEffectBatch last{"save-c8f2-last-byte", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x2aa6U + 37U * 0x1cU + 9U},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xee}}};
    assert(memory.apply(last).accepted);
    const auto complete = memory.checksum();
    assert(!restore_millennium_dos_save_loader_c8f2(save, memory, 0x3000, game, false));
    assert(memory.checksum() == complete);
    assert(restore_millennium_dos_save_loader_c8f2(save, memory, 0x3000, game, true));
    const auto bytes = save.serialized_bytes();
    for (unsigned row = 0; row < 38; ++row) {
        const unsigned at = 0x2aa6U + row * 0x1cU;
        for (unsigned i = 0; i < 4; ++i)
            assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(at + (i < 2 ? i : i + 2U)))
                == static_cast<std::uint8_t>((row * 4U + i) ^ 0xa5U));
        for (unsigned i = 0; i < 2; ++i)
            assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(at + 8U + i))
                == bytes[0x24f6U + row * 2U + i]);
        assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(at + 2U)) == 0xee);
    }
    for (unsigned i = 0; i < 0x98U; ++i)
        assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0xc56cU + i))
            == (i < 0x4cU ? bytes[0x24f6U + i] : static_cast<std::uint8_t>(i ^ 0xa5U)));
}
} // namespace eon::test
