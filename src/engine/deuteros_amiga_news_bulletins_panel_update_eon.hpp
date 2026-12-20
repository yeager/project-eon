#pragma once

#include "engine/deuteros_amiga_news_bulletins_return_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsPanelUpdateEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint16_t prior_word = 0, next_word = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    bool original_execution_observed = false;
};

// $3965c calls $20cba with D0=6. The prior word controls whether
// the old panel image is restored before the new word is stored.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsPanelUpdateEonResult
advance_deuteros_amiga_news_bulletins_panel_update(
    const DeuterosAmigaNewsBulletinsReturnEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsPanelUpdateEonResult result;
    const auto word = read(memory, 0x202bc, 2);
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || previous.stop_before_address != 0x3965c || !graphics.generation || !word || *word > 8U
        || !matches(memory, 0x3965c, 8, "5c4a9782168f9b756ea0d655f83844dcde01822201578be32171266615804915")
        || !matches(memory, 0x20cba, 0x34, "ca35799468d0c3d9063c6a62af1fff7ef7ed162bbdce71ef0d2c8c2167e0125a")) {
        result.error = "Deuteros News Bulletins panel update lacks its owned caller or word"; return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-panel-update-"
        + std::to_string(graphics.generation) + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (*word) {
        if (graphics.display_byte_count != 0x7d00
            || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
            || read(memory, 0x1f168, 4) != graphics.display_base
            || !matches(memory, 0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
            || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
            || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
            || read(memory, 0x42086, 4) != 0x22748) {
            result.error = "Deuteros News Bulletins panel update graphics are unowned"; return result;
        }
        const auto pair = read(memory, 0x20a14U + (*word - 1U) * 4U, 4);
        if (!pair) { result.error = "Deuteros News Bulletins panel coordinates are unowned"; return result; }
        const auto d0 = *pair >> 16U, d1 = *pair & 0xffffU;
        const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
        if (d0 > 0xffU || offset + 15U * 0x28U + 3U > 0x1f40U) {
            result.error = "Deuteros News Bulletins panel geometry is unsupported"; return result;
        }
        constexpr std::array<std::string_view, 8> hashes{{
            "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f",
            "1585a75d32f0f17b4009e8442d50e909dfe1e2b53cd6874a219c6ef37c6e6890",
            "d178161b3bb6a7c4979c61429726db56b2ee1417df622f6018de8e9989bf51c1",
            "295179e7620d34e289c6f5ea8a84bf1701c57aacd77cea83c138e80be33e5755",
            "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
            "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a",
            "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967",
            "a68d984b7092cbbe65d1dc0248987494f3d62428098628d79130a07affc4ed15"}};
        const auto source = 0x422faU + 0x22748U + 4U + (d0 / 9U) * 0x700U + (d0 % 9U) * 12U;
        std::vector<std::uint8_t> pixels;
        for (std::uint32_t row = 0; row < 16; ++row) {
            const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
            if (!bytes) { result.error = "Deuteros News Bulletins panel source is unowned"; return result; }
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
        if (to_hex(sha256(pixels)) != hashes[*word - 1U]) {
            result.error = "Deuteros News Bulletins panel source differs"; return result;
        }
        result.source = source;
        result.destination = graphics.display_base + offset;
        result.copied_bytes = 192;
        add(0x202bc, MemoryTransferElementWidth::word, 0);
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = result.destination + row * 0x28U + column + plane * 0x1f40U;
                    if (!memory.read_linear_range(address, 1)) {
                        result.error = "Deuteros News Bulletins panel destination is unowned"; return result;
                    }
                    add(address, MemoryTransferElementWidth::byte, pixels[row * 12U + column * 4U + plane]);
                }
    }
    auto next = memory;
    if (!effects.effects.empty()) {
        const auto applied = next.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    const auto restored = next.apply({effects.id + "-word", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::big_endian, 6}}});
    if (!restored.accepted) { result.error = restored.error; return result; }
    result.selection_sequence = previous.selection_sequence;
    result.prior_word = static_cast<std::uint16_t>(*word);
    result.next_word = 6;
    result.stop_before_address = 0x39664;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
