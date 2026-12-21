#include "engine/millennium_dos_target_order_cursor_ega.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1;
    vga.function_zero_complete = true;
    vga.current_mode = 0x0e;
    vga.ega_mode_register_profile =
        MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = 0x12a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;

    for (unsigned shift = 0; shift < 8; ++shift) {
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"target-order-ega-cursor-fixture", true, {}};
        const auto put = [&](NativeRuntimeLocation location, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U, location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](unsigned at, std::uint8_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, cs, at}, value);
        };
        const auto word = [&](unsigned at, unsigned value) {
            dos(at, static_cast<std::uint8_t>(value));
            dos(at + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        for (const auto& [start, count] : {std::pair{0xc3cU, 0x12U}, {0xcaaU, 8U},
                 {0xd68U, 0xc1U}, {0xb274U, 4U}, {0x962U, 0x40U}})
            for (unsigned i = 0; i < count; ++i) dos(start + i, (*game)[start - 0x100U + i]);
        dos(0xda05, 4);
        dos(0x7d8, 1);
        word(0x107, 0xa000);
        word(0x7da, 160U + shift);
        word(0x7dc, 150);
        const unsigned destination = 150U * 80U + ((160U + shift) >> 2U);
        const auto background = [](unsigned plane, unsigned row, unsigned col) {
            return static_cast<std::uint8_t>(0x37U + plane * 29U + row * 7U + col * 19U);
        };
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned row = 0; row < 16; ++row)
                for (unsigned col = 0; col < 3; ++col)
                    put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane),
                        destination + row * 80U + col}, background(plane, row, col));
        assert(memory.apply(setup).accepted);

        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1;
        prior.game_segment = cs;
        prior.eon_owned = true;
        prior.map_navigation = true;
        prior.next_instruction = 0xc3c;
        prior.ax = static_cast<std::uint16_t>(destination);
        prior.cx = 16;
        prior.dx = 4;
        prior.target_order_cursor_destination = prior.ax;
        prior.target_order_cursor_saved_si = 0x54;
        const auto drawn = advance_millennium_dos_target_order_cursor_ega(*game, prior, memory, vga);
        assert(drawn.accepted && drawn.checkpoint.next_instruction == 0xb277);
        assert(drawn.checkpoint.si == 0x54 && drawn.checkpoint.cx == shift
            && drawn.checkpoint.dx == 0x3c5 && !drawn.checkpoint.target_order_cursor_destination
            && !drawn.checkpoint.target_order_cursor_saved_si);
        auto wrong = prior;
        ++wrong.generation;
        assert(!advance_millennium_dos_target_order_cursor_ega(*game, wrong, memory, vga).accepted);
        wrong = prior;
        ++wrong.ax;
        assert(!advance_millennium_dos_target_order_cursor_ega(*game, wrong, memory, vga).accepted);
        auto wrong_vga = vga;
        wrong_vga.current_mode = 0x13;
        assert(!advance_millennium_dos_target_order_cursor_ega(*game, prior, memory, wrong_vga).accepted);
        assert(memory.apply(drawn.effects).accepted);
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned row = 0; row < 16; ++row) {
                const auto source = [&](unsigned at) {
                    return (*game)[at - 0x100U + row * 2U];
                };
                const auto source_high = [&](unsigned at) {
                    return (*game)[at - 0x100U + row * 2U + 1U];
                };
                const std::uint32_t image =
                    ((static_cast<std::uint32_t>(source_high(0x962)) << 16U)
                        | (static_cast<std::uint32_t>(source(0x962)) << 8U)) >> shift;
                const std::uint32_t mask = (((static_cast<std::uint32_t>(source_high(0x982)) << 16U)
                    | (static_cast<std::uint32_t>(source(0x982)) << 8U) | 0xffU) >> shift)
                    | ((0xffffffU << (24U - shift)) & 0xffffffU);
                for (unsigned col = 0; col < 3; ++col) {
                    const unsigned bit = 16U - col * 8U;
                    const auto expected = static_cast<std::uint8_t>(
                        (background(plane, row, col) & (mask >> bit)) | (image >> bit));
                    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
                        static_cast<std::uint16_t>(plane), destination + row * 80U + col}) == expected);
                    assert(memory.read_dos_owned_byte(cs, 0x7faU + plane * 48U + row * 3U + col)
                        == background(plane, row, col));
                }
            }
    }
}
