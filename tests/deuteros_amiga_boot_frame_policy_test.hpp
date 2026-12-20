#pragma once

#include "engine/deuteros_amiga_boot_frame_policy_eon.hpp"

#include <cassert>
#include <stdexcept>

inline void test_deuteros_amiga_boot_frame_policy(std::span<const std::uint8_t> boot,
    std::span<const std::uint8_t> auxiliary,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics, const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    const auto revision = live.revision();
    const auto policy = prepare_deuteros_amiga_boot_frame_policy_eon(boot, auxiliary, graphics, live);
    if (!policy.accepted) throw std::runtime_error("Deuteros boot frame policy: " + policy.error);
    assert(policy.frame && policy.generation == graphics.generation && policy.view == 0x12e00
        && policy.load_view_call == 0x131a6 && policy.load_rgb4_call == 0x133aa
        && policy.eon_void_returns && !policy.original_execution_observed
        && policy.frame->plane_base == 0x8ab00 && live.revision() == revision);
    assert(policy.frame->color_indices_sha256 ==
        "a55891e61536aa9d154720f08858b66ca7754b5b72d0bd94578df16ad5fd7e39");
    assert(policy.frame->rgba_sha256 ==
        "9d3a40c805ada5111f9253ef1a06e5f6d0f6a523b8920485b22ea8864e852f65");
    auto conflict = live;
    const auto applied = conflict.apply({"test-boot-frame-palette-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20000}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, 0xff}}});
    assert(applied.accepted);
    assert(!prepare_deuteros_amiga_boot_frame_policy_eon(boot, auxiliary, graphics, conflict).accepted);
    auto damaged = std::vector<std::uint8_t>(boot.begin(), boot.end());
    damaged[0] ^= 1U;
    assert(!prepare_deuteros_amiga_boot_frame_policy_eon(damaged, auxiliary, graphics, live).accepted);
    assert(live.revision() == revision);
}
