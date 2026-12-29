#include "engine/millennium_dos_secondary_list_presentation.hpp"

#include <cassert>

void test_millennium_dos_secondary_list_text(std::span<const std::uint8_t> bank) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x6000;
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-list-text-test", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned offset, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned offset, std::uint16_t value) {
        put(cs, offset, static_cast<std::uint8_t>(value));
        put(cs, offset + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < bank.size(); ++i) put(bs, i, bank[i]);
    put(cs, 0xda13, 6);
    word(0x0116, bs); word(0x972a, 0x2aa6); word(0x972e, 38);
    // Deliberately reverse the bank order to catch index/row confusion.
    for (unsigned i = 0; i < 38; ++i) {
        word(0x2aa8U + i * 0x1cU, static_cast<std::uint16_t>(45U - i));
        put(cs, 0x2aadU + i * 0x1cU, i == 0 ? 0 : i == 1 ? 50 : 100);
    }
    put(cs, 0x9734, 4); put(cs, 0x9735, 5); put(cs, 0x9736, 6);
    assert(memory.apply(setup).accepted);
    const auto view = millennium_dos_secondary_list_text(memory, cs, admitted);
    assert(view && view->header.id == "millennium.dos.secondary.build-sios-for");
    assert(view->header.source_offset == 0xb50 && view->header.source_size == 19);
    assert(view->rows.front().id == "millennium.dos.celestial.39-charon");
    assert(view->rows.back().id == "millennium.dos.celestial.02-mercury");
    for (unsigned i = 0; i < 38; ++i) {
        const unsigned p = bank[(45U - i) * 2U] | (static_cast<unsigned>(bank[(45U - i) * 2U + 1U]) << 8U);
        assert(view->rows[i].source_offset == p);
        const auto text = localize_admitted_game_text(Game::millennium, Platform::dos, view->rows[i], "en", Translator{});
        assert(!text.displayed_text.empty());
    }
    const auto header = localize_admitted_game_text(Game::millennium, Platform::dos,
        view->header, "en", Translator{});
    assert(header.displayed_text == "Build S.I.O.S. for:");
    for (const auto language : supported_launcher_languages()) {
        if (language == "en") continue;
#ifdef EON_LOCALE_DIR
        const auto locale_dir = std::filesystem::path(EON_LOCALE_DIR);
#else
        const auto locale_dir = std::filesystem::path("po");
#endif
        const auto translator = Translator::from_po_file(locale_dir
            / (std::string(language) + ".po"));
        assert(!translator.empty());
        assert(localize_admitted_game_text(Game::millennium, Platform::dos, view->header,
            language, translator).catalog_translation_used);
        for (const auto& row : view->rows)
            assert(localize_admitted_game_text(Game::millennium, Platform::dos, row,
                language, translator).catalog_translation_used);
    }
    const auto partial = millennium_dos_secondary_list_presentation(memory, cs, 1, admitted, {19, 13, 2});
    assert(partial && partial->selected_text.size() == 15);
    const auto& cells = partial->selected_text;
    assert(cells[0].x == 80 && cells[0].y == 56 && cells[0].width == 304
        && cells[0].foreground_index == 15 && cells[0].complete);
    assert(cells[1].x == 80 && cells[1].y == 64 && cells[1].foreground_index == 4);
    assert(cells[2].foreground_index == 5 && cells[3].foreground_index == 6);
    assert(cells[14].x == 240 && cells[14].y == 64 && cells[14].visible_width == 32
        && !cells[14].complete);
    assert(!millennium_dos_secondary_list_presentation(memory, cs, 1, admitted, {3, 1, 0}));
    assert(!millennium_dos_secondary_list_presentation(memory, cs, 1, admitted, {19, 38, 1}));
    auto missing = admitted;
    std::erase_if(missing, [](const AdmittedGameText& t) { return t.id == "millennium.dos.secondary.build-sios-for"; });
    assert(!millennium_dos_secondary_list_text(memory, cs, missing));
    NativeRuntimeEffectBatch duplicate{"secondary-list-text-duplicate", true, {}};
    duplicate.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x2aa8},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 44});
    assert(memory.apply(duplicate).accepted);
    assert(!millennium_dos_secondary_list_text(memory, cs, admitted));
}
