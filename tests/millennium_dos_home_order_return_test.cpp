#include "engine/millennium_dos_home_order_return.hpp"
#include "engine/millennium_dos_home_order_slot.hpp"
#include "engine/millennium_dos_home_order_existing_redraw.hpp"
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
    std::vector<AdmittedGameText> tokens;
    for (const auto& d : game_text_definitions()) {
        if (!d.id.starts_with("millennium.dos.home-order.date-") && d.id != "millennium.dos.home-order.eta") continue;
        assert(verify_game_text_source(d, *bank));
        tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size, "en"});
    }
    assert(tokens.size() == 5);
    for (const bool is_ega : {true, false}) {
        constexpr std::uint16_t cs = 0x4000, pool = 0x6000, text = 0x7000, video = 0x9000;
        const auto& driver = is_ega ? *ega : *mcga;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"home-order-date-fixture", true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
            put(seg, at, static_cast<std::uint8_t>(value));
            put(seg, at + 1, static_cast<std::uint8_t>(value >> 8U));
        };
        for (unsigned i = 0; i < game->size(); ++i) put(cs, 0x100U + i, (*game)[i]);
        assert(memory.apply(setup).accepted);
        setup = {"home-order-date-bank", true, {}};
        for (unsigned i = 0; i < bank->size(); ++i) put(text, i, (*bank)[i]);
        for (unsigned i = 0; i < driver.size(); ++i) put(video, i, driver[i]);
        word(cs, 0x112, 4); word(cs, 0x114, pool); word(cs, 0x116, text);
        word(cs, 0xda2a, 4); put(cs, 0x05c8, 0); put(cs, 0xda05, is_ega ? 4 : 1);
        put(pool, 4, 6); put(pool, 0x12, 14); word(pool, 0x1e, 14); word(pool, 0x14, 45); word(pool, 0x16, 0);
        word(0, 0x024c, 0); word(0, 0x024e, video);
        assert(memory.apply(setup).accepted);
        if (is_ega) {
            NativeRuntimeEffectBatch screen{"home-order-date-screen", true, {}};
            for (unsigned plane = 0; plane < 4; ++plane)
                for (unsigned offset = 0; offset < 16000; ++offset)
                    screen.effects.push_back({screen.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), offset},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
            assert(memory.apply(screen).accepted);
        }
        auto entry = memory;
        setup = {"home-order-return-entry", true, {}};
        word(cs, 0x75a6, 0xadb5); put(cs, 0x75a8, 2); word(cs, 0x75aa, 0xb145);
        put(cs, 0xda1e, 7); put(cs, 0xda39, 0); word(cs, 0xadbb, 0xb145);
        word(pool, 6, 14U << 8U); word(pool, 0x1e, 6);
        const auto row = static_cast<std::uint16_t>((*game)[0x5f9aU - 0x100U + 12U]
            | (static_cast<unsigned>((*game)[0x5f9aU - 0x100U + 13U]) << 8U));
        put(cs, row + 8U, 0);
        assert(entry.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint command;
        command.generation = 1; command.game_segment = cs; command.map_navigation = true;
        command.next_instruction = 0x76e8; command.next_target = command.cx = 0xb145;
        {
            auto probe_memory = entry;
            setup = {"home-slot-probe", true, {}};
            word(cs, 0xda20, 0x4000); word(cs, 0x40ed, 0);
            word(cs, 0x1046, 0x5000); word(cs, 0x1048, pool);
            word(pool, 0x5000, 0);
            for (unsigned i = 0; i < 8; ++i) word(cs, 0x4088 + 4 * i, 1);
            assert(probe_memory.apply(setup).accepted);
            auto request = command;
            request.next_instruction = 0xb22e; request.next_target = 0x894a;
            const auto full = probe_millennium_dos_home_order_slot(*game, probe_memory, request);
            assert(full.accepted && full.checkpoint.next_instruction == 0xb234);
            setup = {"home-slot-free", true, {}};
            word(cs, 0x4090, 0);
            assert(probe_memory.apply(setup).accepted);
            const auto free = probe_millennium_dos_home_order_slot(*game, probe_memory, request);
            assert(free.accepted && free.checkpoint.next_instruction == 0xb23b && free.checkpoint.ax == 8);
            setup = {"home-slot-object", true, {}};
            word(cs, 0x112, 4); word(cs, 0x114, pool); word(cs, 0xda2a, 4);
            put(pool, 4, 6); put(pool, 4 + 0x0e, 14);
            word(pool, 4 + 0x1a, 6); put(pool, 4 + 0x4c, 1);
            word(pool, 4 + 0x1c, 0x1234); put(cs, 0xda39, 0);
            assert(probe_memory.apply(setup).accepted);
            const auto init = initialize_millennium_dos_home_order_slot(*game, probe_memory, free.checkpoint);
            assert(init.accepted && init.checkpoint.next_target == 0xae89);
            assert(probe_memory.apply(init.effects).accepted);
            assert(MillenniumDosHomeOrderCallerFrame::begin_existing(*game, probe_memory, init.checkpoint));
            auto detached_init = init.checkpoint;
            detached_init.next_target = 0;
            assert(!MillenniumDosHomeOrderCallerFrame::begin_existing(*game, probe_memory, detached_init));
            const auto redraw = begin_millennium_dos_existing_home_order_redraw(*game, probe_memory, init.checkpoint);
            assert(redraw.accepted && redraw.checkpoint.next_instruction == 0xaebd);
            assert(probe_memory.apply(redraw.effects).accepted);
            request.next_target = 0;
            assert(!probe_millennium_dos_home_order_slot(*game, probe_memory, request).accepted);
        }
        const auto order = begin_millennium_dos_command_home_order(*game, entry, command);
        assert(order.accepted && order.checkpoint.next_instruction == 0xb269);
        assert(entry.apply(order.effects).accepted);
        const auto frame = MillenniumDosHomeOrderCallerFrame::begin(*game, entry, order);
        assert(frame);
        auto detached_order = order; detached_order.checkpoint.next_instruction = 0xafc4;
        assert(!MillenniumDosHomeOrderCallerFrame::begin(*game, entry, detached_order));
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = is_ega ? 0x0e : 0x13;
        if (is_ega) {
            vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
            vga.ega_mode_graphics_controller_known_mask = 0x13a;
            vga.ega_mode_graphics_controller_registers[8] = 0xff;
        }
        MillenniumDosPostGxSequenceCheckpoint caller;
        caller.generation = 1; caller.game_segment = cs; caller.map_navigation = true;
        caller.si = 0x14; caller.cx = 0x0e0e; caller.ax = 0x6c; caller.dx = 45; caller.next_instruction = 0xaf28;
        const auto result = render_millennium_dos_home_order_date(*game, *bank, driver, memory, vga, video, caller, tokens);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.memory && result.presentation && result.presentation->selected_text.size() == 5);
        assert(result.checkpoint.next_instruction == 0xaf2d && result.checkpoint.si == 0x14
            && result.checkpoint.ax == 0x6c);
        assert(result.memory->read_dos_owned_byte(cs, 0x05ca) == 0xb1);
        assert(!render_millennium_dos_home_order_date(*game, *bank, driver, memory, vga, video, caller, {}).accepted);
        const auto eta = render_millennium_dos_home_order_eta_prefix(*game, *bank, driver, *result.memory,
            vga, video, result.checkpoint);
        if (!eta.accepted) throw std::runtime_error(eta.error);
        assert(eta.memory && eta.checkpoint.next_instruction == 0xaf4d
            && eta.checkpoint.ax == 45 && eta.checkpoint.si == 0x18 && eta.checkpoint.cx == 0
            && eta.checkpoint.dx == 0 && eta.drawn == " 0   0  0");
        assert(eta.memory->read_dos_owned_byte(cs, 0x06db) == 0);
        for (const std::uint8_t format : {1, 2}) {
            auto source = *result.memory;
            NativeRuntimeEffectBatch flag{"eta-format-" + std::to_string(format), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, format}}};
            assert(source.apply(flag).accepted);
            const auto formatted = render_millennium_dos_home_order_eta_prefix(*game, *bank, driver, source,
                vga, video, result.checkpoint);
            assert(formatted.accepted && formatted.drawn == (format == 1 ? "00   0  0" : "0   0  0"));
        }
        const auto tail = advance_millennium_dos_home_order_eta_tail(*game, *bank, driver, *eta.memory,
            vga, video, eta.checkpoint);
        if (!tail.accepted) throw std::runtime_error(tail.error);
        assert(tail.memory && tail.drawn == " 4" && tail.checkpoint.next_instruction == 0x0712
            && tail.checkpoint.ax == '5' && tail.checkpoint.dx == 5 && tail.checkpoint.cx == 0
            && tail.checkpoint.si == eta.checkpoint.si);
        assert(tail.memory->read_dos_owned_byte(cs, 0x06db) == 0);
        const auto returned = finish_millennium_dos_home_order_return(*game, *bank, driver, *tail.memory,
            vga, video, tail.checkpoint, *frame);
        if (!returned.accepted) throw std::runtime_error(returned.error);
        assert(returned.memory && returned.checkpoint.next_instruction == 0xb26e
            && returned.checkpoint.si == tail.checkpoint.si && returned.checkpoint.dx == 5);
        auto bad_return = tail.checkpoint; bad_return.ax = '4';
        assert(!finish_millennium_dos_home_order_return(*game, *bank, driver, *tail.memory,
            vga, video, bad_return, *frame).accepted);
        auto invalid_tail = eta.checkpoint; invalid_tail.ax = 46;
        assert(!advance_millennium_dos_home_order_eta_tail(*game, *bank, driver, *eta.memory,
            vga, video, invalid_tail).accepted);
        auto detached = result.checkpoint; detached.si += 2;
        assert(!render_millennium_dos_home_order_eta_prefix(*game, *bank, driver, *result.memory,
            vga, video, detached).accepted);
        caller.dx = 0;
        assert(!render_millennium_dos_home_order_date(*game, *bank, driver, memory, vga, video, caller, tokens).accepted);
    }
}
