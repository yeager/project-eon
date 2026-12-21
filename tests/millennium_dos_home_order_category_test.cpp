#include "engine/millennium_dos_home_order_category.hpp"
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
        if (d.game != Game::millennium || d.platform != Platform::dos
            || d.source_leaf != "2200AD4.BIN" || !verify_game_text_source(d, *bank)) continue;
        tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size, "en"});
    }
    for (const bool is_ega : {true, false}) {
        constexpr std::uint16_t cs = 0x4000, pool = 0x6000, text = 0x7000, video = 0x9000;
        const auto& driver = is_ega ? *ega : *mcga;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"home-order-category-fixture", true, {}};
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
        setup = {"home-order-category-bank", true, {}};
        for (unsigned i = 0; i < bank->size(); ++i) put(text, i, (*bank)[i]);
        for (unsigned i = 0; i < driver.size(); ++i) put(video, i, driver[i]);
        word(cs, 0x112, 4); word(cs, 0x114, pool); word(cs, 0x116, text);
        word(cs, 0xda2a, 4); word(cs, 0x05ca, 0x1328); word(cs, 0x05cc, text);
        put(cs, 0x05c8, 0); put(cs, 0xda05, is_ega ? 4 : 1);
        put(pool, 4, 6); word(pool, 0x1e, 14); word(pool, 0x14, 45); word(pool, 0x16, 0);
        word(0, 0x024c, 0); word(0, 0x024e, video);
        assert(memory.apply(setup).accepted);
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = is_ega ? 0x0e : 0x13;
        if (is_ega) {
            vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
            vga.ega_mode_graphics_controller_known_mask = 0x13a;
            vga.ega_mode_graphics_controller_registers[8] = 0xff;
        }
        for (unsigned category = 8; category < 46; ++category) {
            auto source = memory;
            NativeRuntimeEffectBatch select{"category-" + std::to_string(category), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, pool, 0x12}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, category}}};
            assert(source.apply(select).accepted);
            MillenniumDosPostGxSequenceCheckpoint caller;
            caller.generation = 1; caller.game_segment = cs; caller.map_navigation = true;
            caller.si = 4; caller.cx = static_cast<std::uint16_t>(0x0e00U | category);
            caller.ax = 0x11e; caller.next_instruction = 0xaee7;
            const auto result = render_millennium_dos_home_order_category(
                *game, *bank, driver, source, vga, video, caller, tokens);
            if (!result.accepted) throw std::runtime_error(std::to_string(category) + ": " + result.error);
            assert(result.memory && result.label && result.checkpoint.next_instruction == 0xaf0e
                && result.checkpoint.ax == category);
            const auto offset = static_cast<unsigned>((*bank)[category * 2U]
                | (static_cast<unsigned>((*bank)[category * 2U + 1U]) << 8U));
            assert(result.label->text.source_offset == offset);
            caller.cx ^= 1U;
            assert(!render_millennium_dos_home_order_category(
                *game, *bank, driver, source, vga, video, caller, tokens).accepted);
        }
    }
}
