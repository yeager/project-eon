#include "engine/millennium_dos_home_order_mcga_presentation.hpp"

#include <cassert>

int main() {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"mcga-home-order-presentation-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned offset, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    constexpr std::uint16_t cs = 0x4000, driver = 0x7000;
    put(0, 0x24c, 0); put(0, 0x24d, 0); put(0, 0x24e, 0); put(0, 0x24f, 0x70);
    put(cs, 0x5c8, 0); put(driver, 0x20, 0x3c); put(driver, 0x21, 0x01);
    put(driver, 0x24, 15); put(driver, 0x25, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x13;
    AdmittedGameText token{"fixture", "Base ", "Base", "2200AD.EXE", {}, 0, 5, "en"};
    const auto cell = capture_millennium_dos_home_order_mcga_text(memory, vga, 1, cs, driver, token);
    assert(cell && cell->x == 632 && cell->y == 0 && cell->width == 80 && cell->height == 8);
    assert(cell->foreground_index == 15 && cell->background_index == 0 && !cell->transparent_background);
    assert(!capture_millennium_dos_home_order_mcga_text(memory, vga, 2, cs, driver, token));
    vga.current_mode = 0x0e;
    assert(!capture_millennium_dos_home_order_mcga_text(memory, vga, 1, cs, driver, token));
}
