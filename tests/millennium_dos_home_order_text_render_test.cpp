#include "engine/millennium_dos_home_order_inline.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto asset = [&](const char* hash) {
        return extract_verified_asset_by_sha256(argv[1],
            "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123", hash);
    };
    const auto game = asset("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = asset("1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    const auto ega = asset("063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    const auto mcga = asset("c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318");
    assert(game && bank && ega && mcga);
    for (const bool is_ega : {true, false}) {
        const auto& driver = is_ega ? *ega : *mcga;
        constexpr std::uint16_t cs = 0x4000, pool = 0x6000, text = 0x7000, video = 0x9000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"home-order-render-setup", true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
            put(seg, at, static_cast<std::uint8_t>(value));
            put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        for (const auto& [start, count] : {std::pair{0xae89U, 0x46U}, {0x05c2U, 6U}, {0x0666U, 0x1cU},
                 {0x05f7U, 27U}, {0x077eU, 0x3fU}, {0x0131U, 13U},
                 {0x06c3U, 0x18U}, {0x0741U, 0x3dU}, {0x04efU, 0x4bU}, {0x0653U, 0x13U}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
        for (unsigned i = 0; i < bank->size(); ++i) put(text, i, (*bank)[i]);
        for (unsigned i = 0; i < driver.size(); ++i) put(video, i, driver[i]);
        word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, text);
        word(cs, 0xda2a, 4); put(cs, 0xda39, 0x11); put(cs, 0x05c8, 1);
        put(cs, 0xda05, is_ega ? 4 : 0x13);
        put(pool, 4, 6); put(pool, 4 + 0x0e, 0x11); word(pool, 4 + 0x1a, 14);
        word(pool, 4 + 0x10, 45); word(pool, 4 + 0x12, 0);
        word(0, 0x024c, 0); word(0, 0x024e, video);
        assert(memory.apply(setup).accepted);
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = is_ega ? 0x0e : 0x13;
        if (is_ega) {
            vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
            vga.ega_mode_graphics_controller_known_mask = 0x13a;
            vga.ega_mode_graphics_controller_registers[8] = 0xff;
        }
        MillenniumDosPostGxSequenceCheckpoint caller;
        caller.generation = 1; caller.game_segment = cs; caller.map_navigation = true;
        caller.si = 4; caller.ax = 0x3b; caller.next_instruction = 0xaebd; caller.next_target = 0x0666;
        auto start = start_millennium_dos_home_order_text(*game, *bank, memory, caller);
        assert(start.result.accepted && memory.apply(start.result.effects).accepted);
        auto cursor = start.cursor;
        unsigned colour_fg = 0, colour_bg = 0, positions = 0, repeats = 0, glyphs = 0, max_depth = 0;
        unsigned display_writes = 0;
        const auto render = [&](MillenniumDosHomeOrderTextCursor current) {
            for (unsigned n = 0; n < 128; ++n) {
                const auto op = memory.read_dos_owned_byte(current.stream.helper_segment, current.stream.helper_offset);
                assert(op);
                colour_fg += *op == 0x10; colour_bg += *op == 0x11;
                positions += *op == 0x16; repeats += *op == 0x12; glyphs += *op >= 0x20;
                const auto step = advance_millennium_dos_home_order_text(*game, *bank, driver, memory, vga, video, current);
                if (!step.result.accepted) throw std::runtime_error(step.result.error);
                for (const auto& effect : step.result.effects.effects)
                    display_writes += is_ega
                        ? effect.location.address_space == NativeRuntimeAddressSpace::ega_planar
                        : effect.location.address_space == NativeRuntimeAddressSpace::dos_segmented
                            && effect.location.segment == 0xa000;
                if (!step.result.effects.effects.empty()) assert(memory.apply(step.result.effects).accepted);
                if (step.complete) return step.result.checkpoint;
                max_depth = std::max<unsigned>(max_depth, step.cursor.stream.stream_call_depth);
                current = step.cursor;
            }
            throw std::runtime_error("Home order text exceeded step bound");
        };
        const auto first = render(cursor);
        assert(first.next_instruction == 0xaebd && !first.next_target);
        assert(colour_fg && colour_bg && positions == 2 && repeats == 1 && !max_depth);
        const auto name = begin_millennium_dos_home_order_name(*game, *bank, memory, first);
        assert(name.accepted && memory.apply(name.effects).accepted);
        const auto second = begin_millennium_dos_home_order_text(*game, *bank, memory, name.checkpoint);
        assert(second);
        const auto done = render(*second);
        assert(done.next_instruction == 0xaec5 && !done.next_target && glyphs && display_writes && !max_depth);
        auto inline_cursor = begin_millennium_dos_home_order_inline(*game, memory, done);
        assert(inline_cursor && inline_cursor->stream.helper_offset == 0xaecb);
        auto invalid = done; invalid.next_target = 0x0666;
        assert(!begin_millennium_dos_home_order_inline(*game, memory, invalid));
        unsigned inline_steps = 0;
        for (; inline_steps < 4; ++inline_steps) {
            const auto step = advance_millennium_dos_home_order_inline(
                *game, driver, memory, vga, video, *inline_cursor);
            assert(step.result.accepted);
            if (!step.result.effects.effects.empty()) assert(memory.apply(step.result.effects).accepted);
            if (step.complete) {
                assert(step.result.checkpoint.next_instruction == 0xaecf && !step.result.checkpoint.next_target);
                break;
            }
            inline_cursor = step.cursor;
        }
        assert(inline_steps == 2);
    }
}
