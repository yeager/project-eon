#pragma once

#include "engine/millennium_dos_save_far_block.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_far_block(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-far-block-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned offset, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0xc829; at < 0xc83c; ++at) put(0x3000, at, game[at - 0x100U]);
    put(0x3000, 0x112, 0x20); put(0x3000, 0x113, 0);
    put(0x3000, 0x114, 0x00); put(0x3000, 0x115, 0x40);
    for (unsigned i = 0; i < 0xa50; ++i) put(0x4000, 0x20U + i, save.serialized_bytes()[0x14cU + i]);
    assert(!capture_millennium_dos_save_far_block(memory, 0x3000, game));
    assert(memory.apply(seed).accepted);
    auto block = capture_millennium_dos_save_far_block(memory, 0x3000, game);
    assert(block && block->segment == 0x4000 && block->offset == 0x20);
    const auto projected = project_millennium_dos_save_far_block(save, *block);
    assert(projected && std::equal(projected->begin(), projected->end(), save.serialized_bytes().begin()));
    block->bytes.pop_back();
    assert(!project_millennium_dos_save_far_block(save, *block));

    // Different segment spellings can still point into the CS image.
    for (const auto& [segment, offset] : {std::pair{0x3100U, 0x20U}, {0xa000U, 0x20U}}) {
        auto aliased = memory;
        seed = {"save-far-alias-fixture", true, {}};
        put(0x3000, 0x112, static_cast<std::uint8_t>(offset));
        put(0x3000, 0x113, static_cast<std::uint8_t>(offset >> 8U));
        put(0x3000, 0x114, static_cast<std::uint8_t>(segment));
        put(0x3000, 0x115, static_cast<std::uint8_t>(segment >> 8U));
        for (unsigned i = 0; i < 0xa50; ++i) put(segment, offset + i, 0x55);
        assert(aliased.apply(seed).accepted);
        assert(aliased.read_dos_owned_byte(segment, offset) == 0x55);
        assert(!capture_millennium_dos_save_far_block(aliased, 0x3000, game));
    }
    seed = {"save-far-wrap-fixture", true, {}};
    put(0x3000, 0x112, 0xf0); put(0x3000, 0x113, 0);
    put(0x3000, 0x114, 0xf0); put(0x3000, 0x115, 0xff);
    assert(memory.apply(seed).accepted);
    assert(!capture_millennium_dos_save_far_block(memory, 0x3000, game));
}
} // namespace eon::test
