#pragma once

#include "engine/millennium_dos_save_partial_prefix.hpp"
#include <algorithm>
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_partial_prefix(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-prefix-fixture", true, {}};
    const auto put = [&](unsigned offset, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc814U, 0x15U}, {0xc85bU, 0x11U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    const auto bytes = save.serialized_bytes();
    for (unsigned i = 0; i < 0x146U; ++i) if (i != 3) put(0xda02U + i, bytes[2U + i]);
    for (unsigned i = 0; i < 5; ++i) {
        put(0x27feU + i * 6U, bytes[0x2099U + i * 4U]);
        put(0x27ffU + i * 6U, bytes[0x209aU + i * 4U]);
    }
    assert(!capture_millennium_dos_save_partial_prefix(memory, 0x3000, game));
    assert(memory.apply(seed).accepted);
    // The later direct reads overwrite this portion of the first transfer.
    seed = {"save-prefix-overwritten-fixture", true, {}};
    for (unsigned at = 0xdb19; at < 0xdb48; ++at) put(at, static_cast<std::uint8_t>(bytes[2U + at - 0xda02U] ^ 0xffU));
    assert(memory.apply(seed).accepted);
    auto prefix = capture_millennium_dos_save_partial_prefix(memory, 0x3000, game);
    assert(prefix);
    prefix->status[3] ^= 0xff;
    auto projected = project_millennium_dos_save_partial_prefix(save, *prefix);
    assert(std::equal(projected.begin(), projected.end(), bytes.begin()));
    for (unsigned at = 0xdb19; at < 0xdb48; ++at)
        assert(projected[2U + at - 0xda02U] == bytes[2U + at - 0xda02U]);
    prefix->interleaved[4] ^= 0x1234;
    projected = project_millennium_dos_save_partial_prefix(save, *prefix);
    assert(projected[0x2097] == bytes[0x2097] && projected[0x2098] == bytes[0x2098]);
    assert(projected[0x20a9] != bytes[0x20a9] || projected[0x20aa] != bytes[0x20aa]);
}
} // namespace eon::test
