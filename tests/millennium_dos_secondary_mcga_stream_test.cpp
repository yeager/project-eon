#include "engine/millennium_dos_secondary_mcga_stream.hpp"

#include <cassert>
#include <set>

void test_millennium_dos_secondary_mcga_stream(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x6000, ds = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-mcga-stream-fixture", true, {}};
    std::set<std::pair<std::uint16_t, unsigned>> written;
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        if (!written.emplace(seg, at).second) return;
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x05f7U, 0x2aU}, {0x0666U, 0x1cU},
             {0x04efU, 0x4bU}, {0x077eU, 0x3fU},
             {0x9e30U, 0x77U}, {0x073cU, 0x42U}, {0x06dcU, 0x60U}, {0x07bdU, 0x19U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(cs, 0x7c12, game[0x7b12]); put(cs, 0x7c15, game[0x7b15]); put(cs, 0x7c17, game[0x7b17]);
    put(cs, 0x06db, 0);
    for (unsigned i = 0; i < bank.size(); ++i) put(bs, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, driver[i]);
    put(cs, 0xda13, 6); put(cs, 0xda05, 1); put(cs, 0x0116, 0); put(cs, 0x0117, bs >> 8U);
    put(cs, 0x7c13, 5); put(cs, 0x7c14, 8); put(cs, 0x7c16, 15);
    put(0, 0x024c, 0); put(0, 0x024d, 0); put(0, 0x024e, 0); put(0, 0x024f, ds >> 8U);
    const auto initialized = memory.apply(setup);
    if (!initialized.accepted) throw std::runtime_error(initialized.error);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x13; vga.function_zero_complete = true;
    using C = MillenniumDosF4DrawCall;
    const auto run = [&](MillenniumDosF4DrawCursor cursor) {
        auto result = execute_millennium_dos_secondary_mcga_stream(game, bank, driver, memory,
            vga, 1, cs, bs, ds, cursor);
        if (!result.accepted) throw std::runtime_error(result.error + " argument=" + std::to_string(cursor.argument));
        const auto applied = memory.apply(result.effects);
        if (!applied.accepted) throw std::runtime_error(applied.error);
    };
    run({C::template_stream, cs, 0, 0x05f7, 0x7c12, 0x9e30});
    assert(memory.read_dos_owned_byte(ds, 0x20) == 40);
    assert(memory.read_dos_owned_byte(ds, 0x21) == 0x50); // row 8, column 5
    run({C::graphics, cs, 0, 0x0666, 0xb7, 0x9e3f});
    assert(memory.read_dos_owned_byte(cs, 0x05c8) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0x64);
    run({C::graphics, cs, 0, 0x0666, 8, 0x9e7f});
    assert(memory.read_dos_owned_byte(cs, 0x05cc) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x05cd) == 0x60);
    run({C::graphics, cs, 38, 0x0666, 0x2f, 0x9fd8});
    assert(memory.read_dos_owned_byte(ds, 0x24) == 14);
    assert(memory.read_dos_owned_byte(ds, 0x25) == 0);
    // $a134 clears the preview with $2f and then redraws the selected
    // record at $a143. The clear stream contains controls only.
    const auto clear = execute_millennium_dos_secondary_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {C::graphics, cs, 38, 0x0666, 0x2f, 0xa13b});
    if (!clear.accepted) throw std::runtime_error("secondary clear: " + clear.error);
    assert(clear.accepted && clear.glyphs_written == 14); // $12 repeats a space fourteen times.
    assert(memory.apply(clear.effects).accepted);
    const auto preview = execute_millennium_dos_secondary_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {C::graphics, cs, 38, 0x0666, 45, 0xa143});
    const unsigned start = bank[90] | (static_cast<unsigned>(bank[91]) << 8U);
    unsigned end = start;
    while (end < bank.size() && bank[end] != 0) ++end;
    assert(end < bank.size() && preview.accepted && preview.glyphs_written == end - start);
    assert(memory.apply(preview.effects).accepted);
    assert(!execute_millennium_dos_secondary_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {C::graphics, cs, 38, 0x0666, 46, 0xa143}).accepted);
    assert(!execute_millennium_dos_secondary_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {C::graphics, cs, 0, 0x0666, 7, 0x9e7f}).accepted);
    vga.current_mode = 0x0e;
    assert(!execute_millennium_dos_secondary_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {C::graphics, cs, 0, 0x0666, 8, 0x9e7f}).accepted);
    // Completed-list calls have different return addresses and record storage.
    NativeRuntimeEffectBatch completed{"completed-mcga-fixture", true, {}};
    const auto set = [&](unsigned at, std::uint8_t value) {
        completed.effects.push_back({completed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < 0x5a; ++i) set(0x9d71 + i, game[0x9c71 + i]);
    set(0xda13, 0); set(0xda1e, 0); set(0x2aa0, 1); set(0x2aa1, 0);
    set(0x972a, 0x22); set(0x972b, 0x9a); set(0x972e, 1); set(0x972f, 0);
    set(0x7c12, 0x16); set(0x9a24, 8); set(0x9a25, 0);
    assert(memory.apply(completed).accepted);
    vga.current_mode = 0x13;
    using P = MillenniumDosCompletedDrawPhase;
    const auto templ = execute_millennium_dos_completed_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {P::template_stream, cs, 0, 0x05f7, 0x7c12, 0x9da5});
    assert(templ.accepted);
    const auto graphics = execute_millennium_dos_completed_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {P::graphics, cs, 0, 0x0666, 8, 0x9da9});
    assert(graphics.accepted);
    assert(!execute_millennium_dos_completed_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {P::graphics, cs, 0, 0x0666, 9, 0x9da9}).accepted);
    assert(!execute_millennium_dos_completed_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {P::template_stream, cs, 0, 0x05f7, 0x7c12, 0x9e30}).accepted);
    completed = {"completed-navigation-mcga-fixture", true, {}};
    for (unsigned i = 0; i < 0x6e; ++i) set(0xa0d6 + i, game[0x9fd6 + i]);
    set(0xda1e, 2); set(0x9726, 1); set(0x9727, 0);
    set(0x972c, 0x22); set(0x972d, 0x9a);
    assert(memory.apply(completed).accepted);
    assert(execute_millennium_dos_completed_mcga_navigation_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {cs, 1, 8, 0x0666, 0x2f, 0xa13b}).accepted);
    assert(execute_millennium_dos_completed_mcga_navigation_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {cs, 1, 8, 0x0666, 8, 0xa143}).accepted);
    assert(!execute_millennium_dos_completed_mcga_navigation_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {cs, 1, 9, 0x0666, 9, 0xa143}).accepted);
    completed = {"mcga-dialog-fixture", true, {}};
    for (unsigned i = 0; i < 0x2d; ++i) set(0x830f + i, game[0x820f + i]);
    set(0x05c8, 0); assert(memory.apply(completed).accepted);
    MillenniumDosSecondarySpecialDialog dialog;
    dialog.accepted = true; dialog.indices[0] = 0x16a;
    const unsigned ptr = 0x16a * 2;
    dialog.offsets[0] = static_cast<std::uint16_t>(bank[ptr] | (static_cast<unsigned>(bank[ptr+1]) << 8U));
    dialog.sizes[0] = 31;
    const auto rendered = execute_millennium_dos_mcga_dialog_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, dialog, 0);
    if (!rendered.accepted) throw std::runtime_error(rendered.error);
    assert(rendered.glyphs_written > 0);
    assert(!execute_millennium_dos_mcga_dialog_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, dialog, 4).accepted);
    completed = {"completed-nested-mcga-fixture", true, {}};
    set(0xda1e, 0); set(0x9a24, 82); set(0x9a25, 0);
    assert(memory.apply(completed).accepted);
    const auto nested = execute_millennium_dos_completed_mcga_stream(game, bank, driver, memory,
        vga, 1, cs, bs, ds, {P::graphics, cs, 0, 0x0666, 82, 0x9da9});
    if (!nested.accepted) throw std::runtime_error("completed nested: " + nested.error);
    assert(nested.glyphs_written > 0);
}
