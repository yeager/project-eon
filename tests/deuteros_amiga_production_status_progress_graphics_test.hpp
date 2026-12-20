#pragma once

#include "engine/deuteros_amiga_production_status_progress_graphics_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_production_status_progress_graphics(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::uint32_t at, std::uint32_t value) {
        assert(target.apply({"progress-graphics-fixture-" + std::to_string(at) + "-" + std::to_string(value), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set(memory, 0x410d8, 0x50000);
    set(memory, 0x1f974, 0x50881);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    DeuterosAmigaProductionStatusKnownTextEon text;
    text.accepted = text.eon_rendered = true; text.generation = text.selection_sequence = text.host_event_count = 1;
    text.stop_before_address = 0x24d06; text.call_target = 0x41966; text.d0 = 1; text.d1 = 0x881;
    text.cursor_after = 0x50881;
    auto damaged = memory;
    const auto byte = read(damaged, 0x6ca4a, 1);
    assert(byte);
    assert(damaged.apply({"progress-graphics-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x6ca4a}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_progress_graphics(text, display, damaged).accepted
        && damaged.checksum() == checksum);
    const auto result = advance_deuteros_amiga_production_status_progress_graphics(text, display, memory);
    if (!result.accepted) throw std::runtime_error("Production progress graphics: " + result.error);
    assert(result.accepted && result.stop_before_address == 0x24d0c && result.copied_bytes == 1104
        && read(memory, 0x415f0, 2) == 0x804e && read(memory, 0x410c8, 2) == 8
        && read(memory, 0x410ca, 2) == 3);
    std::vector<std::uint8_t> overlay;
    for (std::uint32_t row = 0; row < 3; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane)
            for (std::uint32_t col = 0; col < 4; ++col) {
                const auto scratch = read(memory, 0x256c0 + plane * 0x1a40 + row * 0x38 + col, 1);
                assert(scratch);
                assert(read(memory, 0x50881 + plane * 0x1f40 + row * 0x28 + col, 1) == scratch);
                overlay.push_back(static_cast<std::uint8_t>(*scratch));
            }
    assert(to_hex(sha256(overlay)) == "17b0761f87b081d5cf10757ccc89f12be355c70e2e29df288b65b30710dcbcd1");
}
} // namespace eon::test
