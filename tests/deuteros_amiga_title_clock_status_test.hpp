#pragma once

#include "engine/deuteros_amiga_title_clock_status_eon.hpp"
#include "engine/deuteros_amiga_title_clock_service_eon.hpp"
#include "engine/deuteros_amiga_clock_paula_eon.hpp"

#include <cassert>

namespace eon::test {
// Synthetic interval boundaries over the real, admitted title code.
inline void check_deuteros_amiga_title_clock_status(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    for (unsigned scenario = 0; scenario < 4; ++scenario) {
        auto next = memory;
        const auto applied = next.apply({"test-clock-status-" + std::to_string(scenario), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, scenario == 1 ? 1U : 0U},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20278}, MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian, scenario == 2 ? 0xfffffffeU : 0U},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2027c}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, scenario == 3 ? 96U : 0U},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2027e}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, 100},
            {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20280}, MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian, 1},
            {7, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c2}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, 9999}}});
        assert(applied.accepted);
        const auto counter = advance_deuteros_amiga_title_vblank_counter(1, 1, next);
        const auto prefix = advance_deuteros_amiga_title_clock_prefix(1, 1, counter, 0x203a4, next);
        assert(prefix.accepted);
        auto bad = prefix;
        ++bad.date_after;
        const auto before = next.checksum();
        assert(!advance_deuteros_amiga_title_clock_status(bad, next).accepted && next.checksum() == before);
        const auto aggregate = read(next, 0x1378e, 4);
        const auto first = read(next, 0x13792, 4);
        const auto last = read(next, 0x137f2, 4);
        assert(aggregate && first && last);
        const auto result = advance_deuteros_amiga_title_clock_status(prefix, next);
        assert(result.accepted && result.stop_before_address == 0x20462
            && result.paused == (scenario == 1) && result.counter_wrapped == (scenario == 2)
            && result.period_wrapped == (scenario == 3) && result.subperiod_wrapped == (scenario == 3));
        if (scenario == 0) {
            {
                auto silent = next;
                NativeRuntimeEffectBatch setup{"test-clock-paula-silent", true, {}};
                const auto word = [&](std::uint32_t at, std::uint16_t value) {
                    setup.effects.push_back({setup.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, at},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value});
                };
                word(0x3f7be, 0); word(0x3f7c0, 0);
                for (unsigned i = 0; i < 4; ++i) {
                    for (unsigned offset = 0; offset < 12; offset += 2)
                        word(0x3f7c2U + i * 14U + offset, 0);
                }
                assert(silent.apply(setup).accepted);
                DeuterosClockPaulaRegisters registers;
                assert(advance_deuteros_clock_paula_silent(result, silent, registers) == 0x20478U);
                assert(registers.channels_known && registers.dma_known == 15 && registers.dma == 15);
                assert(read(silent, 0x3f7be, 2) == 0);
            }
            for (const unsigned count : {0U, 1U, 2U}) {
                auto service_memory = next;
                const auto setup = service_memory.apply({"test-clock-service-" + std::to_string(count), true, {
                    {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 15},
                    {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40357},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, count},
                    {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3fd10},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
                assert(setup.accepted);
                auto detached = result;
                detached.accepted = false;
                const auto before_service = service_memory.checksum();
                assert(!advance_deuteros_amiga_title_clock_service(detached, service_memory)
                    && service_memory.checksum() == before_service);
                assert(advance_deuteros_amiga_title_clock_service(result, service_memory)
                    == (count ? 0x3fdd0U : 0x40372U));
                assert(read(service_memory, 0x40357, 1) == (count ? count - 1U : 2U));
            }
            auto corrupted = next;
            const auto code = read(corrupted, 0x40358, 1);
            assert(code);
            const auto setup = corrupted.apply({"test-clock-service-code", true, {
                {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 15},
                {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40358},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *code ^ 1U}}});
            assert(setup.accepted);
            const auto before_service = corrupted.checksum();
            assert(advance_deuteros_amiga_title_clock_service(result, corrupted) == 0x2046cU
                && corrupted.checksum() == before_service);
            for (const unsigned count : {0U, 1U}) {
                auto audio = next;
                const auto setup_audio = audio.apply({"test-clock-audio-" + std::to_string(count), true, {
                    {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22d34},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
                    {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3fd10},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
                    {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3fd14},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, count}}});
                assert(setup_audio.accepted);
                const auto stop = advance_deuteros_amiga_title_clock_service(result, audio);
                assert(count ? stop == 0x3fdd0U : (stop == 0x3fd3cU || stop == 0x3fdd0U));
                assert(read(audio, 0x3fd14, 1) == (count ? 0U : 7U));
            }
        }
        if (scenario == 3) {
            assert(read(next, 0x1378e, 4) == *aggregate + 1U
                && read(next, 0x13792, 4) == *first + 1U && read(next, 0x137f2, 4) == *last + 1U
                && read(next, 0x202c2, 2) == 0 && read(next, 0x20291, 1) == 1
                && read(next, 0x20292, 1) == 1);
        }
    }
}
} // namespace eon::test
