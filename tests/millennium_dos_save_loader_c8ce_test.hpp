#pragma once

#include "engine/millennium_dos_save_loader_c8ce.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_loader_c8ce(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-c8ce-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc8ceU, 0x24U}, {0xc685U, 0x0cU}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    for (const auto& [start, size] : {std::pair{0xdb1cU, 0x38U}, {0xdb19U, 3U},
            {0x97c2U, 0x260U}, {0xc56cU, 0x98U}})
        for (unsigned i = 0; i < size; ++i)
            if (start + i != 0xc603U) put(start + i, 0);
    assert(memory.apply(seed).accepted);
    const auto before = memory.checksum();
    assert(!restore_millennium_dos_save_loader_c8ce(save, memory, 0x3000, game));
    assert(memory.checksum() == before);
    NativeRuntimeEffectBatch last{"save-c8ce-last-byte", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0xc603},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(last).accepted);
    assert(!restore_millennium_dos_save_loader_c8ce(save, memory, 0, game));
    assert(restore_millennium_dos_save_loader_c8ce(save, memory, 0x3000, game));
    const auto bytes = save.serialized_bytes();
    for (const auto& [dest, source, size] : {
            std::array<unsigned, 3>{0xdb1c, 0x21c3, 0x38}, {0xdb19, 0x21fb, 3},
            {0x97c2, 0x21fe, 0x260}, {0xc56c, 0x245e, 0x98}})
        for (unsigned i = 0; i < size; ++i)
            assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(dest + i))
                == bytes[source + i]);
}
} // namespace eon::test
