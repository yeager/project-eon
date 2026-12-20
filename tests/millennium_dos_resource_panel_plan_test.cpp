#include "engine/millennium_dos_resource_panel_plan.hpp"
#include "engine/millennium_dos_resource_presentation.hpp"

#include <cassert>

void test_millennium_dos_resource_panel_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> gx) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x5000, record = 0x3800;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-resource-source", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(cs, at, static_cast<std::uint8_t>(value));
        put(cs, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x76e8U, 2U}, {0x8180U, 0xb3U},
             {0x7c2cU, 0x38U}, {0x5b1fU, 0x1bU}, {0x30e7U, 0x10U},
             {0x55b0U + 0x0dU * 6U, 6U}, {0x55b0U + 0x70U * 6U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    word(0xda20, record); word(0x0116, data); word(0x75aa, 0x8180);
    word(0x105c, 180); put(cs, 0xda05, 4); put(cs, 0x07d8, 0);
    put(cs, record + 0x2b, 1);
    for (unsigned i = 0; i < 15; ++i) {
        word(record + 0x3eU + 2U * i, static_cast<std::uint16_t>(i * 17U));
        word(record + 0x5eU + 2U * i, static_cast<std::uint16_t>(i * 13U));
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0x76e8; prior.next_target = prior.cx = 0x8180;
    const auto plan = plan_millennium_dos_resource_panel(game, bank, gx, memory, prior);
    assert(plan.accepted && plan.second_graphic && plan.record == record && plan.values[14] == 182
        && plan.rows[14].label_value == 238 && plan.rows[14].index == 0xef
        && plan.rows[14].label_position == 0x1414 && plan.rows[14].extra_position == 0x1423);
    std::vector<AdmittedGameText> admitted;
    for (const auto& definition : game_text_definitions()) {
        if (definition.source_language != "en" || definition.source_leaf != "2200AD4.BIN"
            || definition.source_sha256 != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
            continue;
        const auto row = std::ranges::find_if(plan.rows, [&](const auto& r) {
            return r.offset == definition.source_offset && r.size == definition.source_size;
        });
        if (row == plan.rows.end()) continue;
        assert(verify_game_text_source(definition, bank));
        admitted.push_back({std::string(definition.id), std::string(definition.original_text),
            std::string(definition.canonical_english), std::string(definition.source_leaf),
            std::string(definition.source_sha256), definition.source_offset, definition.source_size, "en"});
    }
    auto presentation = prior;
    presentation.map_navigation = presentation.map_resource_panel = true;
    presentation.resource_foreground = 14;
    for (unsigned i = 0; i < 15; ++i) {
        presentation.resource_drawn[i] = plan.rows[i].size;
        presentation.resource_background[i].resize(plan.rows[i].size * 16U * 8U);
    }
    const auto view = millennium_dos_resource_presentation(presentation, admitted);
    assert(view && view->selected_text.size() == 15
        && view->selected_text[10].text.id == "millennium.dos.planet.material-iron"
        && view->selected_text[14].y == 160 && view->selected_text[0].foreground_index == 14);
    presentation.resource_background[0].clear();
    assert(!millennium_dos_resource_presentation(presentation, admitted));
    prior.next_target = 0x8181;
    assert(!plan_millennium_dos_resource_panel(game, bank, gx, memory, prior).accepted);
}
