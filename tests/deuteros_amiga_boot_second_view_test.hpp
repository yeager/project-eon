#pragma once

#include "engine/deuteros_amiga_boot_second_view_bridge_eon.hpp"

#include <cassert>
#include <stdexcept>

inline void test_deuteros_amiga_boot_second_view(std::span<const std::uint8_t> image,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    const std::array<DeuterosAmigaBootGraphicsReturn, 7> returns{{
        {0x13154, 0x13158, graphics.library_token, -0xc6},
        {0x13188, 0x1318c, graphics.library_token, -0xd8},
        {0x1319a, 0x1319e, graphics.library_token, -0xd2},
        {0x131a6, 0x131aa, graphics.library_token, -0xde},
        {0x131bc, 0x131c0, graphics.library_token, -0x168},
        {0x131cc, 0x131d0, graphics.library_token, -0xcc},
        {0x13202, 0x13206, graphics.library_token, -0x186}}};
    const auto revision = live.revision();
    const auto token_before = live.read_linear_range(0x12fec, 4);
    const auto second = prepare_deuteros_amiga_boot_second_view_bridge_eon(image, graphics, live);
    if (!second.accepted) throw std::runtime_error("Second View bridge: " + second.error);
    assert(second.generation == graphics.generation && second.stop_before_address == 0x132b4
        && !second.original_execution_observed && live.revision() == revision);
    auto private_memory = live;
    if (!private_memory.apply(second.effects).accepted) throw std::runtime_error("Second View effects rejected");
    // The bridge transfers caller stores only, never the pending library token.
    assert(private_memory.read_linear_range(0x12fec, 4) == token_before);
    assert(prepare_deuteros_amiga_boot_second_view_bridge_eon(image, graphics, private_memory).accepted);
    const auto bytes = [&private_memory](std::uint32_t address, std::size_t count) {
        return private_memory.read_linear_range(address, count);
    };
    assert(bytes(0x12f00, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2f, 0x12}}));
    assert(bytes(0x12f36, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2f, 0x62}}));
    assert(bytes(0x12f66, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x2f, 0x3a}}));
    assert(bytes(0x12ff0, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x40, 0}}));
    assert(bytes(0x12f42, 4) == std::optional<std::vector<std::uint8_t>>({{0, 1, 0x40, 0}}));
    auto boot = DeuterosAmigaBootstrapLifecycle::begin(image,
        {graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
            graphics.library_token, 0x10000, 0x80000});
    if (!boot || boot->advance() != 0x12910 || boot->open_boot_trackdisk() != 0x1291c
        || boot->finish_boot_open() != 0x12a6a || boot->begin_display_dispatch() != 0x1300c
        || boot->open_boot_graphics() != 0x13028 || boot->query_boot_memory() != 0x13058
        || !boot->initialize_boot_bitmap()) throw std::runtime_error("Boot graphics fixture failed");
    const auto first = boot->initialize_boot_view_links();
    if (!first) throw std::runtime_error("Boot first View fixture failed");
    const DeuterosAmigaBootstrapExecResources resources{
        graphics.generation, 0x1000, 0x12dca, 0x7fff0, 0x1100, 0x1200, 0x1300,
        graphics.library_token, 0x10000, 0x80000};
    const auto policy = prepare_deuteros_amiga_boot_graphics_policy_eon(*first, resources, boot->memory());
    assert(policy.accepted && !policy.library_memory_effects_modeled && !policy.original_execution_observed
        && policy.selected_plane_base == 0x8ab00 && policy.returns.size() == returns.size());
    for (std::size_t i = 0; i < returns.size(); ++i)
        assert(policy.returns[i].call == returns[i].call
            && policy.returns[i].return_address == returns[i].return_address
            && policy.returns[i].library == returns[i].library
            && policy.returns[i].vector == returns[i].vector);
    auto invalid_resources = resources;
    ++invalid_resources.graphics_library_token;
    assert(!prepare_deuteros_amiga_boot_graphics_policy_eon(*first, invalid_resources, boot->memory()).accepted);
    invalid_resources = resources;
    invalid_resources.free_chip_bytes = 0;
    assert(!prepare_deuteros_amiga_boot_graphics_policy_eon(*first, invalid_resources, boot->memory()).accepted);
    auto damaged = boot->memory();
    assert(damaged.apply({"test-boot-graphics-code-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13154},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    assert(!prepare_deuteros_amiga_boot_graphics_policy_eon(*first, resources, damaged).accepted);
    assert(boot->initialize_boot_second_view() && !boot->initialize_boot_second_view());
    assert(private_memory.apply({"test-second-view-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12f00},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x7f}}}).accepted);
    assert(!prepare_deuteros_amiga_boot_second_view_bridge_eon(image, graphics, private_memory).accepted);
    auto token_conflict = live;
    if (!token_conflict.apply({"test-second-view-token-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fec},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint8_t>((graphics.library_token >> 24U) ^ 1U)}}}).accepted)
        throw std::runtime_error("Second View conflict fixture rejected");
    assert(!prepare_deuteros_amiga_boot_second_view_bridge_eon(image, graphics, token_conflict).accepted);
    assert(live.revision() == revision);
}
