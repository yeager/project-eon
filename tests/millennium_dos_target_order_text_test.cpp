#include "engine/millennium_dos_target_order_inline.hpp"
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
        constexpr std::uint16_t cs = 0x4000, pool = 0x6000, text = 0x7000, video = 0x9000, object = 0x54;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"target-order-text-source", true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
            put(seg, at, static_cast<std::uint8_t>(value));
            put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0xb0c0U, 0x41U},
                 {0xb269U, 0x0fU}, {0xae89U, 0x3cU}, {0x0666U, 0x1cU}, {0x05f7U, 27U},
                 {0xaec5U, 0x0aU}, {0x05c2U, 6U},
                 {0x077eU, 0x3fU}, {0x0131U, 13U}, {0x06c3U, 0x18U}, {0x0741U, 0x3dU},
                 {0x04efU, 0x4bU}, {0x0653U, 0x13U}})
            for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
        for (unsigned i = 0; i < bank->size(); ++i) put(text, i, (*bank)[i]);
        for (unsigned i = 0; i < driver.size(); ++i) put(video, i, driver[i]);
        word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, text);
        word(cs, 0xda2a, object); word(cs, 0xada6, 9);
        word(cs, 0xada8, 0x1234); word(cs, 0xadaa, 0x5678);
        put(cs, 0xda1e, 7); put(cs, 0xda39, 0); put(cs, 0x05c8, 1);
        put(cs, 0xda05, is_ega ? 4 : 0x13);
        for (unsigned at : {0x740fU, 0x7410U, 0x7411U, 0x7412U,
                 0x75aeU, 0x75acU, 0x75adU, 0x75a8U}) put(cs, at, 0);
        put(pool, object, 6); put(pool, object + 0x0e, 17); word(pool, object + 0x1a, 3);
        word(0, 0x024c, 0); word(0, 0x024e, video);
        assert(memory.apply(setup).accepted);
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = is_ega ? 0x0e : 0x13;
        if (is_ega) {
            vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
            vga.ega_mode_graphics_controller_known_mask = 0x13a;
            vga.ega_mode_graphics_controller_registers[8] = 0xff;
        }
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
        prior.map_navigation = true; prior.next_instruction = 0xb8ac;
        const auto confirm = finish_millennium_dos_target_confirmation(*game, memory, prior, pool);
        assert(confirm.accepted && memory.apply(confirm.effects).accepted);
        const auto redraw = begin_millennium_dos_target_order_redraw(*game, memory, confirm.checkpoint);
        assert(redraw.accepted && memory.apply(redraw.effects).accepted);
        auto start = start_millennium_dos_target_order_text(*game, *bank, memory, redraw.checkpoint);
        assert(start.result.accepted && memory.apply(start.result.effects).accepted);
        unsigned writes = 0;
        const auto render = [&](MillenniumDosHomeOrderTextCursor cursor) {
            for (unsigned i = 0; i < 128; ++i) {
                const auto step = advance_millennium_dos_target_order_text(
                    *game, *bank, driver, memory, vga, video, cursor);
                if (!step.result.accepted) throw std::runtime_error(step.result.error);
                for (const auto& effect : step.result.effects.effects)
                    writes += effect.location.address_space == NativeRuntimeAddressSpace::ega_planar
                        || (effect.location.address_space == NativeRuntimeAddressSpace::dos_segmented
                            && effect.location.segment == 0xa000);
                if (!step.result.effects.effects.empty()) assert(memory.apply(step.result.effects).accepted);
                if (step.complete) return step.result.checkpoint;
                cursor = step.cursor;
            }
            throw std::runtime_error("Target order text exceeded step bound");
        };
        const auto first = render(start.cursor);
        assert(first.next_instruction == 0xaebd && !first.next_target && first.cx == 0x0309);
        const auto name = begin_millennium_dos_target_order_name(*game, *bank, memory, first);
        assert(name.accepted && memory.apply(name.effects).accepted);
        const auto second = begin_millennium_dos_target_order_text(*game, *bank, memory, name.checkpoint);
        assert(second && second->index == 0x47);
        const auto done = render(*second);
        assert(done.next_instruction == 0xaec5 && !done.next_target && writes);
        auto inline_cursor = begin_millennium_dos_target_order_inline(*game, *bank, memory, done);
        assert(inline_cursor);
        const auto initial_inline = *inline_cursor;
        bool inline_complete = false;
        for (unsigned i = 0; i < 8; ++i) {
            const auto step = advance_millennium_dos_target_order_inline(
                *game, *bank, driver, memory, vga, video, *inline_cursor);
            if (!step.result.accepted) throw std::runtime_error(step.result.error);
            if (!step.result.effects.effects.empty()) assert(memory.apply(step.result.effects).accepted);
            if (step.complete) {
                assert(step.result.checkpoint.next_instruction == 0xaecf && !step.result.checkpoint.next_target);
                assert(step.result.checkpoint.ax == 0x47 && step.result.checkpoint.cx == 0x0309);
                assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0xcf);
                assert(memory.read_dos_owned_byte(cs, 0x05cb) == 0xae);
                inline_complete = true;
                break;
            }
            inline_cursor = step.cursor;
        }
        assert(inline_complete);
        auto foreign_inline = initial_inline;
        foreign_inline.caller.cx = 0x0e09;
        assert(!advance_millennium_dos_target_order_inline(
            *game, *bank, driver, memory, vga, video, foreign_inline).result.accepted);
        auto detached = redraw.checkpoint; detached.cx = 0x0e09;
        assert(!begin_millennium_dos_target_order_text(*game, *bank, memory, detached));
        auto damaged = *bank; damaged[0] ^= 1;
        assert(!begin_millennium_dos_target_order_text(*game, damaged, memory, name.checkpoint));
    }
}
