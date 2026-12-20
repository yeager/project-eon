#pragma once

#include "engine/deuteros_amiga_title_clock_delivery_eon.hpp"

#include <cassert>

namespace eon::test {
// Synthetic clock edge states on a private copy of admitted source memory.
// The caller supplies code and owned bytes from the real title fixture.
inline void check_deuteros_amiga_title_clock_prefix(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto seed = [](NativeRuntimeMemory& next, std::uint32_t tick, std::uint32_t pause) {
        return next.apply({"test-clock-edge-" + std::to_string(tick) + "-" + std::to_string(pause), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13788},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, tick},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1378a},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 17},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40410},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0xfffffffeU},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c6},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, pause},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted;
    };
    for (const auto tick : {0U, 196U, 199U}) {
        for (const auto pause : {0U, 1U}) {
            auto next = memory;
            assert(seed(next, tick, pause));
            const auto counter = advance_deuteros_amiga_title_vblank_counter(1, 1, next);
            assert(counter.accepted);
            const auto before = next.checksum();
            assert(!advance_deuteros_amiga_title_clock_prefix(1, 1, counter, 0, next).accepted);
            assert(next.checksum() == before);
            const auto result = advance_deuteros_amiga_title_clock_prefix(1, 1, counter, 0x203a4, next);
            const bool wrap = !pause && tick + 4U >= 200U;
            assert(result.accepted && result.eon_applied && !result.original_execution_observed
                && result.paused == (pause != 0) && result.wrapped == wrap
                && result.ticks_after == (pause ? tick : (tick + 4U) % 200U)
                && result.date_after == (wrap ? 18U : 17U)
                && result.elapsed_after == (pause ? 0xfffffffeU : 2U)
                && result.stop_before_address == 0x203de);
            assert(read(next, 0x13788, 2) == result.ticks_after
                && read(next, 0x1378a, 4) == result.date_after
                && read(next, 0x40410, 4) == result.elapsed_after);
        }
    }
}

// Model the local VBL branch with explicit synthetic service state.
inline void check_deuteros_amiga_title_clock_delivery(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    for (unsigned phase = 0; phase < 8; ++phase) {
        auto next = memory;
        const auto applied = next.apply({"test-clock-delivery-" + std::to_string(phase), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20294},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202ba},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, phase},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c396},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}});
        assert(applied.accepted);
        const auto counter = advance_deuteros_amiga_title_vblank_counter(1, 1, next);
        assert(counter.accepted);
        auto blocked = next;
        assert(blocked.apply({"test-clock-palette-block", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20295},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
        const auto before = blocked.checksum();
        assert(!advance_deuteros_amiga_title_clock_delivery(1, 1, counter, blocked).accepted);
        assert(blocked.checksum() == before);
        const auto result = advance_deuteros_amiga_title_clock_delivery(1, 1, counter, next);
        assert(result.accepted && read(next, 0x202ba, 1) == ((phase + 1U) & 0xffU));
    }
}

inline void check_deuteros_amiga_vbl_sequence_draw(const NativeRuntimeMemory& memory,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto fixture = memory;
    auto display = graphics;
    display.display_base = 0x900000;
    NativeRuntimeEffectBatch setup{"vbl-sequence-display-fixture", true, {}};
    const auto put = [&](std::uint32_t address, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x410d8, Width::longword, display.display_base);
    put(0x42086, Width::longword, 0x22748);
    for (std::uint32_t i = 0; i < display.display_byte_count; ++i)
        put(display.display_base + i, Width::byte, 0);
    assert(fixture.apply(setup).accepted);
    for (std::uint32_t group = 0; group < 8; ++group) {
        const auto phase = static_cast<std::uint8_t>(group * 8U);
        auto next = fixture;
        assert(next.apply({"vbl-sequence-fixture-" + std::to_string(group), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202ba}, Width::byte,
                NativeRuntimeByteOrder::big_endian, phase},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc}, Width::word,
                NativeRuntimeByteOrder::big_endian, group + 1U}}}).accepted);
        const auto detail = read(next, 0x20a16U + group * 4U, 2);
        assert(detail);
        const auto before = next.checksum();
        auto damaged = next;
        const auto source = 0x422faU + 0x22748U + 4U + group * 0x700U + group * 12U;
        assert(damaged.apply({"vbl-damaged-" + std::to_string(group), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, source}, Width::byte,
            NativeRuntimeByteOrder::big_endian, *read(damaged, source, 1) ^ 1U}}}).accepted);
        const auto damaged_before = damaged.checksum();
        assert(!draw_deuteros_amiga_vbl_sequence(graphics.generation, 1, phase, graphics, damaged)
            && damaged.checksum() == damaged_before);
        assert(next.checksum() == before);
        if (!draw_deuteros_amiga_vbl_sequence(display.generation, 1, phase, display, next)) {
            throw std::runtime_error("VBL draw rejected group=" + std::to_string(group)
                + " base=" + std::to_string(graphics.display_base)
                + " live=" + std::to_string(read(next, 0x410d8, 4).value_or(0))
                + " table=" + std::to_string(read(next, 0x42086, 4).value_or(0))
                + " branch=" + std::to_string(matches(next, 0x20372, 0x32,
                    "5e7847e20e047bdd0900fafe8ac959d4b21f934ed0a94c8fa46654804a06be0f"))
                + " helper=" + std::to_string(matches(next, 0x41a68, 0x56,
                    "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")));
        }
        const auto destination = display.display_base + (*detail >> 8U) + (*detail & 255U) * 0x28U;
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    assert(read(next, destination + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read(memory, source + row * 0x70U + column * 4U + plane, 1));
    }
}

inline void check_deuteros_amiga_vbl_palette(const NativeRuntimeMemory& memory,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    for (unsigned bank = 0; bank < 4; ++bank) {
        auto next = memory;
        NativeRuntimeEffectBatch setup{"vbl-palette-fixture-" + std::to_string(bank), true, {}};
        const auto put = [&](std::uint32_t address, W width, std::uint32_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        put(0x20294, W::word, 0x0501);
        put(0x20296, W::word, 3);
        put(0x202b8, W::byte, bank);
        put(0x202ba, W::byte, 1);
        put(0x202c8, W::word, 0);
        put(0x1c396, W::byte, 0);
        put(0x12fec, W::longword, graphics.library_token);
        put(0x12e16, W::longword, 0x12ec4);
        put(0x12ec8, W::longword, 0x12ecc);
        put(0x12ee8, W::word, 0);
        assert(next.apply(setup).accepted);
        const auto expected = read(next, 0x20298U + bank * 8U, 2);
        const auto counter = advance_deuteros_amiga_title_vblank_counter(graphics.generation, 1, next);
        assert(counter.accepted && expected);
        const auto result = advance_deuteros_amiga_title_clock_delivery(
            graphics.generation, 1, counter, next, &graphics);
        if (!result.accepted || result.vblank_color14 != *expected
            || read(next, 0x20294, 2) != 0x0501 || read(next, 0x20296, 2) != 4
            || read(next, 0x12ee8, 2) != expected)
            throw std::runtime_error("Deuteros VBL palette: " + result.error
                + " accepted=" + std::to_string(result.accepted)
                + " expected=" + std::to_string(*expected)
                + " color=" + std::to_string(result.vblank_color14.value_or(0xffff))
                + " count=" + std::to_string(read(next, 0x20294, 2).value_or(0xffff))
                + " index=" + std::to_string(read(next, 0x20296, 2).value_or(0xffff))
                + " map=" + std::to_string(read(next, 0x12ee8, 2).value_or(0xffff)));
        assert(result.accepted && result.vblank_color14 == *expected
            && read(next, 0x20294, 2) == 0x0501 && read(next, 0x20296, 2) == 4
            && read(next, 0x12ee8, 2) == expected);
    }
}
} // namespace eon::test
