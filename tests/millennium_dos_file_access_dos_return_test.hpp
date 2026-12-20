#pragma once

#include "engine/millennium_dos_file_access_dos_return.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_access_dos_return(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-access-dos-return-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0x53aU, 0x6dU}, {0xc6d5U, 0x15U},
            {0xc7e5U, 0x15U}, {0xc958U, 0x1cU}, {0xc60cU, 0x34U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    put(0xda13, 3); put(0x6e92, 0); put(0xc640, 0); put(0xc641, 0);
    put(0xda00, 0); put(0xda01, 0);
    assert(memory.apply(seed).accepted);
    const auto mode = [&](std::uint8_t value) {
        NativeRuntimeEffectBatch batch{"file-access-dos-mode-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x6e92},
              MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value}}};
        assert(memory.apply(batch).accepted);
    };
    for (std::uint8_t load : {std::uint8_t{0}, std::uint8_t{1}}) {
        for (bool carry : {false, true}) {
            mode(load);
            const auto request = dispatch_millennium_dos_file_access_slot(memory, 0x3000, game, true);
            assert(request);
            const auto before = memory.checksum();
            assert(!complete_millennium_dos_file_access(memory, 0x3000, game, *request,
                {0, 2, carry}));
            assert(memory.checksum() == before);
            const auto ax = static_cast<std::uint16_t>(carry ? 2 : 5);
            const auto continuation = complete_millennium_dos_file_access(memory, 0x3000, game, *request,
                {request->dos_wrapper, ax, carry});
            assert(continuation && continuation->carry == carry && continuation->handle_or_error == ax);
            assert(continuation->instruction == (carry ? (load ? 0xc657 : 0xc652)
                                                      : (load ? 0xc7fa : 0xc6ea)));
            assert(memory.read_dos_owned_byte(0x3000, 0xda00) == ax);
            assert(memory.read_dos_owned_byte(0x3000, 0xda01) == 0);
        }
    }
}
} // namespace eon::test
