#pragma once

#include "engine/deuteros_amiga_training_control_text_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingNumbersEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::array<std::uint32_t, 4> values{}, positions{};
    std::uint32_t cursor_after = 0, stop_before_address = 0;
    bool eon_rendered = false, original_execution_observed = false;
};

// $24298 formats the first longword and then three conditional words.
// The admitted path has zero condition words and zero subsequent values.
[[nodiscard]] inline DeuterosAmigaTrainingNumbersEonResult
advance_deuteros_amiga_training_numbers(const DeuterosAmigaTrainingControlTextEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingNumbersEonResult result;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x24298 || previous.cursor != graphics.display_base + 0x1047U
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x24298, 0x32, "ebcb50ed93905aaeaf27c121f3c9b210b1da933018933c26b0cc0248b5ad709c")
        || !matches(memory, 0x19d54, 0x16, "2f7ddaa4d559ac7e56e8005ed35a6d9988ebbdfa6b54341ec96f017f41636047")
        || !matches(memory, 0x1fe6c, 0x0e, "93c1d6525f0f3366074ede0064a68436dd42b1c03525880000d3a758499d3bb9")
        || !matches(memory, 0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")) {
        result.error = "Deuteros Training numbers lack their owned caller, values or renderer";
        return result;
    }
    struct Profile {
        std::uint32_t first;
        std::array<std::uint32_t, 3> offsets;
        std::array<std::string_view, 3> hashes;
    };
    static constexpr std::array<Profile, 3> profiles{{
        {0x1c913, {0x499, 0x4a1, 0x4a9}, {
            "5e36d2307916e5fb628ec70d65c0ae145cf5e4d785ea33cf98c881a0c5ec41c1",
            "668f7e1bfb5b250b0f4522706755cec4ed7d4fe2dbb422dc4eb95ea333920007",
            "f2e7e9defc37abf498dd82f057eb1ca6e44586004879957c874175c9aed37d33"}},
        {0x1c950, {0x4d6, 0x4de, 0x4e6}, {
            "637ded54f9c84eaac76f57e5d71a54ffe7f93bd7765f9f04240ce8f72fa8d251",
            "6f00b5320c42164d605098516c431ebbb0ba09b123cc69f2a4081c239a7360b3",
            "4fe3dcefc97be3b13e0da55aacb6b3d1dab90a1ad04fe9bb2e672be9bb8ab938"}},
        {0x1c94c, {0x4d2, 0x4da, 0x4e2}, {
            "4324ed3488d6e708d3631da067227633cf10dbc2f2df0c1a67553282670642bb",
            "a6d6b1d54e084195b347c9c9fd0f997142cb5dd7b7763cfecdf7fd566601d993",
            "e3d9bbb035a5750fc48a9306d37544b005e0bcd4d9aba7d4538d2c0afde91430"}}}};
    const auto profile = std::ranges::find(profiles, previous.source, &Profile::first);
    if (profile == profiles.end()) {
        result.error = "Deuteros Training number language bank is unsupported"; return result;
    }
    constexpr std::array<std::string_view, 3> stream_hashes{
        "16c6a3e48c64a44bab435203a5b832a8ae021c9bb68f4435797e3a0af8840e44",
        "b4fa8d80b05de3bc047b2235c4201ae07ec83b280919dffb7a959349ae7c60c9",
        "24cfc5490afceec568e5d91a080bd8f725c9bdd8a1ae4fbfad5b5f4ae8874269"};
    for (std::uint32_t i = 0; i < 3; ++i)
        if (read(memory, 0x1c4c8U + i * 2U, 2) != profile->offsets[i]
            || !matches(memory, 0x1c4c8U + i * 2U, 2, profile->hashes[i])
            || !matches(memory, 0x1c482U + profile->offsets[i], 8, stream_hashes[i])) {
            result.error = "Deuteros Training number control stream differs"; return result;
        }
    result.values = {6000, 0, 0, 0};
    result.positions = {previous.cursor, graphics.display_base + 0xf11U,
        graphics.display_base + 0xf19U, graphics.display_base + 0xf21U};
    constexpr std::array<std::uint32_t, 4> colors{15, 12, 8, 13};
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto masks = memory.read_linear_range(0x1f8ec, 0x80);
    if (!font || !masks) { result.error = "Deuteros Training number glyphs are unowned"; return result; }
    NativeRuntimeEffectBatch effects{"deuteros-training-numbers-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t field = 0; field < 4; ++field) {
        const auto offset = result.positions[field] - graphics.display_base;
        if (offset >= 0x1f40U || offset % 0x28U + 4U > 0x28U || offset / 0x28U + 8U > 200U) {
            result.error = "Deuteros Training number exceeds the owned display"; return result;
        }
        const auto count = field == 0 ? 4U : 3U;
        const std::array<std::uint8_t, 4> glyphs = field == 0
            ? std::array<std::uint8_t, 4>{'6', '0', '0', '0'}
            : std::array<std::uint8_t, 4>{' ', ' ', '0', ' '};
        for (std::uint32_t col = 0; col < count; ++col)
            for (std::uint32_t row = 0; row < 8; ++row)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = result.positions[field] + col + row * 0x28U + plane * 0x1f40U;
                    if (!memory.read_linear_range(address, 1)) {
                        result.error = "Deuteros Training number destination is unowned"; return result;
                    }
                    const auto bits = (*font)[(glyphs[col] - 0x20U) * 8U + row];
                    const auto pixel = ((*masks)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                        | ((*masks)[colors[field] * 8U + plane * 2U + 1U] & bits);
                    add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
                }
    }
    result.cursor_after = result.positions[3] + 3U;
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f954);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f974, MemoryTransferElementWidth::longword, result.cursor_after);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.stop_before_address = 0x242ca;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
