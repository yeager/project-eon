#pragma once

#include "engine/deuteros_amiga_boot_init_bitmap_eon.hpp"

#include <cassert>
#include <stdexcept>

// The boot image is borrowed from the real ADF. The two virtual memory
// budgets are explicit Eon policy cases, not historical Exec observations.
inline void test_deuteros_amiga_boot_init_bitmap(
    const std::span<const std::uint8_t> boot_image) {
    using namespace eon;
    for (const std::uint32_t base : {0xab00U, 0x8ab00U}) {
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch boot{"test-deuteros-boot-bitmap-image", true, {}};
        for (std::size_t i = 0; i < boot_image.size(); ++i)
            boot.effects.push_back({i + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12800U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, boot_image[i]});
        boot.effects.push_back({boot.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fec},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1400});
        boot.effects.push_back({boot.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff4},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, base});
        if (!memory.apply(boot).accepted) throw std::runtime_error("Boot bitmap fixture rejected");
        const auto before = memory.checksum();
        const auto rejected = initialize_deuteros_amiga_boot_bitmap_eon(1, 0x1402, memory);
        assert(!rejected.accepted && memory.checksum() == before);
        const auto result = initialize_deuteros_amiga_boot_bitmap_eon(1, 0x1400, memory);
        if (!result.accepted) throw std::runtime_error("Boot bitmap: " + result.error);
        assert(result.eon_initialized && !result.original_execution_observed
            && result.bitmap == 0x12e3a && result.plane_base == base
            && result.stop_before_address == 0x13148);
        assert(memory.read_linear_range(0x12e3a, 8)
            == std::optional{std::vector<std::uint8_t>{0, 40, 0, 200, 0, 4, 0, 0}});
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto bytes = memory.read_linear_range(0x12e42U + plane * 4U, 4);
            assert(bytes);
            std::uint32_t value = 0;
            for (const auto byte : *bytes) value = (value << 8U) | byte;
            assert(value == base + plane * 0x1f40U);
        }
    }
}
