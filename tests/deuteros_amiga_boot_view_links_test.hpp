#pragma once

#include "engine/deuteros_amiga_bootstrap_lifecycle.hpp"
#include "engine/deuteros_amiga_boot_view_bridge_eon.hpp"

#include <cassert>
#include <stdexcept>

// Boot bytes are borrowed from the verified ADF. The virtual OS resources
// are Eon policy, not an observed original Exec allocation.
inline void test_deuteros_amiga_boot_view_links(std::span<const std::uint8_t> image) {
    using namespace eon;
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(image,
        {1, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300, 0x1400, 0x10000, 0x80000});
    if (!boot || boot->advance() != 0x12910 || boot->open_boot_trackdisk() != 0x1291c
        || boot->finish_boot_open() != 0x12a6a || boot->begin_display_dispatch() != 0x1300c
        || boot->open_boot_graphics() != 0x13028 || boot->query_boot_memory() != 0x13058)
        throw std::runtime_error("Boot View fixture could not reach memory query");
    assert(!boot->initialize_boot_view_links());
    const auto bitmap = boot->initialize_boot_bitmap();
    if (!bitmap) throw std::runtime_error("Boot View fixture lacks bitmap");
    auto damaged = boot->memory();
    const auto before = damaged.checksum();
    assert(damaged.apply({"test-boot-view-corrupt-plane", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12e42},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1234}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!initialize_deuteros_amiga_boot_view_links_eon(*bitmap, damaged).accepted
        && damaged.checksum() == damaged_checksum && before != damaged_checksum);
    const auto links = boot->initialize_boot_view_links();
    if (!links) throw std::runtime_error("Boot View links were not admitted");
    assert(links->view == 0x12e00 && links->viewport == 0x12e12
        && links->raster_info == 0x12e62 && links->bitmap == 0x12e3a
        && links->stop_before_address == 0x13154 && !links->original_execution_observed
        && boot->exec()->state().phase == 13);
    const auto& memory = boot->memory();
    assert(memory.read_linear_range(0x12e00, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2e, 0x12}}));
    assert(memory.read_linear_range(0x12e36, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2e, 0x62}}));
    assert(memory.read_linear_range(0x12e66, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2e, 0x3a}}));
    assert(memory.read_linear_range(0x12e2a, 4) == std::optional<std::vector<std::uint8_t>>({{1, 0x40, 0, 0xc8}}));
    assert(memory.read_linear_range(0x12ecc, 40) == std::optional{std::vector<std::uint8_t>(40, 0)});
    assert(!boot->initialize_boot_view_links());
}

inline void test_deuteros_amiga_boot_view_bridge(std::span<const std::uint8_t> image,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    const auto revision = live.revision();
    const auto bridge = prepare_deuteros_amiga_boot_view_bridge_eon(image, graphics, live);
    if (!bridge.accepted) throw std::runtime_error("Boot View bridge: " + bridge.error);
    auto private_memory = live;
    if (!private_memory.apply(bridge.effects).accepted) throw std::runtime_error("Boot View effects rejected");
    assert(!bridge.original_execution_observed && live.revision() == revision);
    assert(private_memory.read_linear_range(0x12e66, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2e, 0x3a}}));
    assert(private_memory.read_linear_range(0x12e36, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2e, 0x62}}));
    assert(private_memory.read_linear_range(0x12e00, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2e, 0x12}}));
    assert(prepare_deuteros_amiga_boot_view_bridge_eon(image, graphics, private_memory).accepted);
    assert(private_memory.apply({"test-boot-view-bridge-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12e00},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x7f}}}).accepted);
    const auto conflict = private_memory.revision();
    assert(!prepare_deuteros_amiga_boot_view_bridge_eon(image, graphics, private_memory).accepted
        && private_memory.revision() == conflict && live.revision() == revision);
}
