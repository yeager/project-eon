#pragma once

#include "engine/deuteros_amiga_load_view_links_eon.hpp"
#include "data/amiga_adf.hpp"

#include <cassert>
#include <stdexcept>

// Source bytes are borrowed directly from the verified ADF. The link graph
// and accepted-return receipt are explicit synthetic test state, not captures.
inline void test_deuteros_amiga_load_view_links(const eon::AmigaAdf& disk) {
    using namespace eon;
    for (const std::uint32_t view : {0x12e00U, 0x12f00U}) {
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-deuteros-load-view-links", true, {}};
        const auto add = [&setup](std::uint32_t address, MemoryTransferElementWidth width,
                                  std::uint32_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        const auto code = disk.bytes(0x6ed0, 46);
        for (std::size_t i = 0; i < code.size(); ++i)
            add(0x216d0U + static_cast<std::uint32_t>(i), MemoryTransferElementWidth::byte, code[i]);
        using W = MemoryTransferElementWidth;
        add(0x12fec, W::longword, 0xff0000);
        add(0x21696, W::word, view == 0x12e00 ? 2 : 3);
        add(view, W::longword, view + 0x12);
        add(view + 0x2a, W::word, 320);
        add(view + 0x2c, W::word, 200);
        add(view + 0x36, W::longword, view + 0x62);
        add(view + 0x66, W::longword, view + 0x3a);
        add(view + 0x3a, W::word, 40);
        add(view + 0x3c, W::word, 200);
        add(view + 0x3f, W::byte, 4);
        const auto base = view == 0x12e00 ? 0x8ab00U : 0x14000U;
        add(view == 0x12e00 ? 0x12ff4 : 0x12ff0, W::longword, base);
        for (std::uint32_t plane = 0; plane < 4; ++plane)
            add(view + 0x42 + plane * 4U, W::longword, base + plane * 8000U);
        if (!memory.apply(setup).accepted) throw std::runtime_error("LoadView fixture rejected");
        DeuterosAmigaLoadViewReceipt receipt{1, 10, 11, 0x216ee, 0x216f2, view,
            0xff0000, -0xde, 0x216f2, 0xdff01f, 0x20};
        const auto revision = memory.revision();
        const auto valid = validate_deuteros_amiga_load_view_links_eon(receipt, 1, 0xff0000, memory);
        if (!valid.accepted) throw std::runtime_error("LoadView fixture: " + valid.error);
        assert(valid.view == view && valid.bitmap == view + 0x3a
            && valid.raster_info == view + 0x62 && valid.planes[3] == base + 24000U
            && !valid.original_execution_observed && memory.revision() == revision);
        // The title's later OpenLibrary setup replaces $12ff4 without
        // rewriting the boot bitmap's four plane pointers.
        assert(memory.apply({"test-title-replaces-display-cell", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff4}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0xff0100}}}).accepted);
        const auto diverged = validate_deuteros_amiga_load_view_links_eon(receipt, 1, 0xff0000, memory);
        assert(diverged.accepted && diverged.planes[0] == base);
        auto invalid = receipt;
        invalid.wait_value = 0;
        assert(!validate_deuteros_amiga_load_view_links_eon(invalid, 1, 0xff0000, memory).accepted);
        invalid = receipt;
        invalid.wait_sequence = invalid.call_sequence;
        assert(!validate_deuteros_amiga_load_view_links_eon(invalid, 1, 0xff0000, memory).accepted);
        assert(!validate_deuteros_amiga_load_view_links_eon(receipt, 2, 0xff0000, memory).accepted);
        assert(memory.apply({"test-load-view-broken-link", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, view + 0x66}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
        assert(!validate_deuteros_amiga_load_view_links_eon(receipt, 1, 0xff0000, memory).accepted);
    }
}
