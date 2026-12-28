#pragma once

#include "engine/deuteros_amiga_boot_bitmap_bridge_eon.hpp"

#include <cassert>
#include <stdexcept>

// Borrow the real boot image and live graphics capability from the host test.
// The memory copies below are private test state, never original media.
inline void test_deuteros_amiga_boot_bitmap_bridge(
    std::span<const std::uint8_t> boot_image,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    const auto revision = live.revision();
    const auto bridge = prepare_deuteros_amiga_boot_bitmap_bridge_eon(boot_image, graphics, live);
    if (!bridge.accepted) throw std::runtime_error("Boot bitmap bridge: " + bridge.error);
    assert(!bridge.original_execution_observed && bridge.plane_base == 0x8ab00
        && bridge.effects.fully_admitted && bridge.effects.effects.size() == 28
        && live.revision() == revision);
    auto private_memory = live;
    assert(private_memory.apply(bridge.effects).accepted);
    assert(private_memory.read_linear_range(0x12ff4, 4)
        == std::optional<std::vector<std::uint8_t>>({{0, 8, 0xab, 0}}));
    assert(private_memory.read_linear_range(0x12e3a, 8)
        == std::optional<std::vector<std::uint8_t>>({{0, 40, 0, 200, 0, 4, 0, 0}}));
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        const auto address = 0x8ab00U + plane * 0x1f40U;
        assert(private_memory.read_linear_range(0x12e42U + plane * 4U, 4)
            == std::optional<std::vector<std::uint8_t>>({{
                static_cast<std::uint8_t>(address >> 24U),
                static_cast<std::uint8_t>(address >> 16U),
                static_cast<std::uint8_t>(address >> 8U), static_cast<std::uint8_t>(address)}}));
    }
    // Both the original boot preimage and the final bytes are admissible.
    assert(prepare_deuteros_amiga_boot_bitmap_bridge_eon(boot_image, graphics, private_memory).accepted);
    assert(private_memory.apply({"test-boot-bitmap-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12e3a},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x7f}}}).accepted);
    const auto conflict_revision = private_memory.revision();
    assert(!prepare_deuteros_amiga_boot_bitmap_bridge_eon(boot_image, graphics, private_memory).accepted
        && private_memory.revision() == conflict_revision);
    auto invalid_graphics = graphics;
    invalid_graphics.library_token = 0;
    assert(!prepare_deuteros_amiga_boot_bitmap_bridge_eon(boot_image, invalid_graphics, live).accepted);
    auto damaged = std::vector<std::uint8_t>(boot_image.begin(), boot_image.end());
    damaged[0] ^= 1U;
    assert(!prepare_deuteros_amiga_boot_bitmap_bridge_eon(damaged, graphics, live).accepted
        && live.revision() == revision);
}
