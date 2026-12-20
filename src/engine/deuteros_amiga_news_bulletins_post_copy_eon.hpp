#pragma once

#include "engine/deuteros_amiga_news_bulletins_copy_loop_eon.hpp"
#include "engine/deuteros_amiga_post_copy_descriptor_eon.hpp"

namespace eon {

// Restore the zero saved at $20c06. The clear bit selects the second
// descriptor at $416b4; its packet clears a different display rectangle.
[[nodiscard]] inline DeuterosAmigaPostCopyDescriptorEonResult
decode_deuteros_amiga_news_bulletins_post_copy(
    const DeuterosAmigaNewsBulletinsSelectorEonResult& selector,
    const DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaPostCopyDescriptorEonResult result;
    if (!selector.accepted || !selector.selection_sequence || !selector.selector.eon_selected
        || selector.selector.saved_word != 0 || selector.selector.descriptor != 0xbd
        || !previous.eon_completed || previous.saved_word != 0 || previous.helper_calls != 10
        || previous.copied_bytes != 1920 || previous.d6_word != 0xffff
        || previous.stop_before_address != 0x20c58 || !graphics.generation
        || previous.generation != graphics.generation || selector.selector.generation != graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x20a10, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x20c58, 0x24, "3cc1f7a6e7b19947966e380eccda748f676cb084160a8d7ac3e0aa32fc233242")
        || !matches(memory, 0x416b4, 14, "08030167a64eba6e911a1461433da5326927850249f8a933eee643c0d14450d9")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || read(memory, 0x4229e, 4) != 0x34b2a
        || !matches(memory, 0x76e24, 8, "7056103f4df9ff8ed478abed0dd9cffff8385cbd18377665e026c532e9d57d43")
        || read(memory, 0x76e2a, 2) != 0) {
        result.error = "Deuteros News Bulletins post-copy descriptor lacks its owned caller or source";
        return result;
    }
    const auto destination = graphics.display_base + 0x1540U;
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-post-copy-"
        + std::to_string(graphics.generation) + "-" + std::to_string(selector.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x416b4, MemoryTransferElementWidth::word, 0xbd);
    add(0x410c8, MemoryTransferElementWidth::word, 12);
    add(0x410ca, MemoryTransferElementWidth::word, 0x8010);
    add(0x410cc, MemoryTransferElementWidth::word, 3);
    add(0x410ce, MemoryTransferElementWidth::word, 16);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 6; ++column) {
                const auto address = destination + plane * 0x1f40U + row * 0x28U + column;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News Bulletins post-copy destination is unowned"; return result;
                }
                add(address, MemoryTransferElementWidth::byte, 0);
            }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = graphics.generation;
    result.checkpoint.source = 0x76e24;
    result.checkpoint.source_cursor = 0x76e2a;
    result.checkpoint.destination = destination;
    result.checkpoint.output_bytes = 384;
    result.checkpoint.saved_word = 0;
    result.checkpoint.descriptor = 0xbd;
    result.checkpoint.width = 12;
    result.checkpoint.height = 0x8010;
    result.checkpoint.packet_count = 1;
    result.checkpoint.eon_decoded = true;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
