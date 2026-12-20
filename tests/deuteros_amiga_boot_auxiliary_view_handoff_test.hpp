#pragma once

#include "engine/deuteros_amiga_boot_auxiliary_view_handoff_eon.hpp"

#include <cassert>
#include <stdexcept>

inline void test_deuteros_amiga_boot_auxiliary_view_handoff(
    std::span<const std::uint8_t> boot, std::span<const std::uint8_t> auxiliary,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    const auto revision = live.revision();
    const auto result = prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(
        boot, auxiliary, graphics, live);
    if (!result.accepted) throw std::runtime_error("Boot auxiliary View handoff: " + result.error);
    assert(!result.original_execution_observed && result.generation == graphics.generation
        && result.view == 0x12e00 && result.bitmap == 0x12e3a && result.plane_base == 0x8ab00
        && result.stop_before_address == 0x133aa && result.effects.effects.size() == 32000
        && result.palette_call == 0x133aa && result.palette_viewport == 0x12e12
        && result.palette_source == 0x20000 && result.palette_library == graphics.library_token
        && live.revision() == revision);
    auto memory = live;
    const auto applied = memory.apply(result.effects);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    const auto decoded = decode_deuteros_amiga_bootstrap_auxiliary(auxiliary);
    for (std::size_t i = 0; i < result.palette_rgb4.size(); ++i)
        assert(result.palette_rgb4[i] == ((std::uint16_t(decoded.bytes[i * 2U]) << 8U)
            | decoded.bytes[i * 2U + 1U]));
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        const auto bytes = memory.read_linear_range(0x8ab00U + plane * 8000U, 8000);
        assert(bytes);
        for (std::uint32_t word = 0; word < 4000; ++word)
            for (std::uint32_t byte = 0; byte < 2; ++byte)
                assert((*bytes)[word * 2U + byte] == decoded.bytes[0x20U + (word * 4U + plane) * 2U + byte]);
    }
    // Re-admission of matching bytes is safe. A single conflicting owned
    // byte must reject the entire handoff without modifying the input.
    assert(prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(boot, auxiliary, graphics, memory).accepted);
    assert(memory.apply({"test-boot-auxiliary-conflict", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x8ab00}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint8_t>(decoded.bytes[0x20] ^ 1U)}}}).accepted);
    const auto conflict_revision = memory.revision();
    assert(!prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(boot, auxiliary, graphics, memory).accepted
        && memory.revision() == conflict_revision);
    auto corrupt = std::vector<std::uint8_t>(auxiliary.begin(), auxiliary.end());
    corrupt[0] ^= 1U;
    assert(!prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(boot, corrupt, graphics, live).accepted);
    auto invalid_graphics = graphics;
    invalid_graphics.library_token = 0;
    assert(!prepare_deuteros_amiga_boot_auxiliary_view_handoff_eon(boot, auxiliary, invalid_graphics, live).accepted);
    assert(live.revision() == revision);
}
