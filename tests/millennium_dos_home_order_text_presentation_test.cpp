#include "engine/millennium_dos_home_order_text_presentation.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto bank = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(bank);
    // The first stream sets the colours and resets the position after clearing.
    assert((*bank)[0x5a5] == 0x10 && (*bank)[0x5a6] == 15);
    assert((*bank)[0x5a7] == 0x11 && (*bank)[0x5a8] == 0);
    assert((*bank)[0x5a9] == 0x16 && (*bank)[0x5aa] == 0 && (*bank)[0x5ab] == 0);
    assert((*bank)[0x5af] == 0x16 && (*bank)[0x5b0] == 0 && (*bank)[0x5b1] == 0);
    std::vector<AdmittedGameText> tokens;
    for (const auto& d : game_text_definitions()) {
        if (d.id != "millennium.dos.research-project.probe" && d.id != "millennium.dos.research-project.sios")
            continue;
        assert(verify_game_text_source(d, *bank));
        tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size, "en"});
    }
    assert(tokens.size() == 2);
    for (const unsigned index : {0x42U, 0x47U}) {
        const unsigned table = 2 * index;
        const unsigned offset = (*bank)[table] | ((*bank)[table + 1] << 8U);
        const unsigned size = index == 0x42 ? 6 : 9;
        assert((*bank)[offset + size] == 0);
        MillenniumDosHomeOrderTextCursor cursor;
        cursor.caller.generation = 1; cursor.caller.game_segment = 0x4000;
        cursor.caller.map_navigation = true; cursor.caller.next_instruction = 0xaec5;
        cursor.caller.next_target = 0x0666; cursor.caller.ax = static_cast<std::uint16_t>(index);
        cursor.stream = cursor.caller; cursor.stream.next_instruction = 0x067b;
        cursor.stream.next_target = 0x05f7; cursor.stream.helper_segment = 0x7000;
        cursor.stream.remaining = 1; cursor.index = static_cast<std::uint16_t>(index);
        cursor.start = static_cast<std::uint16_t>(offset); cursor.end = static_cast<std::uint16_t>(offset + size);
        for (unsigned count = 0; count <= size; ++count) {
            cursor.stream.helper_offset = static_cast<std::uint16_t>(offset + count);
            const auto view = millennium_dos_home_order_text_presentation(cursor, tokens);
            assert(view && view->generation == 1 && view->selected_text.size() == (count ? 1U : 0U));
            if (!count) continue;
            const auto& cell = view->selected_text.front();
            assert(cell.x == 0 && cell.y == 0 && cell.width == size * 16 && cell.visible_width == count * 16);
            assert(cell.foreground_index == 15 && cell.background_index == 0 && cell.complete == (count == size));
            assert(cell.text.source_offset == offset && cell.text.source_size == size);
        }
        auto invalid = cursor; invalid.stream.stream_call_depth = 1;
        assert(!millennium_dos_home_order_text_presentation(invalid, tokens));
        invalid = cursor; invalid.caller.ax = 0x3b;
        assert(!millennium_dos_home_order_text_presentation(invalid, tokens));
        auto corrupt = tokens; for (auto& token : corrupt) token.source_sha256.clear();
        assert(!millennium_dos_home_order_text_presentation(cursor, corrupt));
        assert(!millennium_dos_home_order_text_presentation(cursor, {}));
    }
}
