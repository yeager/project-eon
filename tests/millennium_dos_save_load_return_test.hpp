#pragma once

#include "engine/millennium_dos_save_load_return.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_load_return(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-load-return-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0xc955U, 3U}, {0xc974U, 0x0cU},
            {0x9cddU, 0x3cU}, {0x76cfU, 0x21U}})
        for (unsigned i = 0; i < size; ++i) put(0x3000, start + i, game[start + i - 0x100U]);
    for (unsigned row = 0; row < 23; ++row) {
        const bool complete = row == 0 || row == 2 || row == 7 || row == 8
            || row == 15 || row == 16 || row == 22;
        put(0x3000, 0x281cU + row * 0x1cU + 7U, complete ? (row == 22 ? 0xff : 0x64) : 0x63);
    }
    for (unsigned at = 0x2aa0; at < 0x2aa5; ++at) put(0x3000, at, 0xee);
    put(0x6000, 0x100, 0x74); put(0x6000, 0x101, 0xc9);
    put(0x6000, 0x102, 0xe9); put(0x6000, 0x103, 0x76);
    assert(memory.apply(seed).accepted);
    const auto before = memory.checksum();
    // Missing $da1b prevents even the index writes.
    assert(!restore_millennium_dos_save_load_indexes(memory, 0x3000, game, 0x6000, 0x100));
    assert(memory.checksum() == before);
    NativeRuntimeEffectBatch flag{"save-load-return-flag", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0xda1b},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    assert(memory.apply(flag).accepted);
    assert(!restore_millennium_dos_save_load_indexes(memory, 0x3000, game, 0x6000, 0x102));
    const auto step = restore_millennium_dos_save_load_indexes(memory, 0x3000, game, 0x6000, 0x100);
    assert(step && step->next_instruction == 0xc979 && step->stack_offset == 0x102);
    for (const auto& [at, value] : {std::pair{0x2aa0U, 7U}, {0x2aa1U, 0U},
            {0x2aa2U, 0xa1U}, {0x2aa3U, 0x81U}, {0x2aa4U, 0x82U}, {0xda1bU, 1U}})
        assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(at)) == value);
    assert(!finish_millennium_dos_save_load_return(memory, 0x3000, game, 0x6000, 0x102, false));
    const auto done = finish_millennium_dos_save_load_return(memory, 0x3000, game, 0x6000, 0x102, true);
    assert(done && done->next_instruction == 0x7455 && done->stack_offset == 0x104);
}
} // namespace eon::test
