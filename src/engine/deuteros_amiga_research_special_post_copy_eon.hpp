#pragma once

#include "engine/deuteros_amiga_research_special_copy_loop_eon.hpp"
#include "engine/deuteros_amiga_post_copy_descriptor_eon.hpp"

namespace eon {

// The restored zero word has bit six clear. $20c6a reads the live
// adjustment byte; only the zero-adjustment $bd stream is admitted here.
[[nodiscard]] inline DeuterosAmigaPostCopyDescriptorEonResult
decode_deuteros_research_special_post_copy(
    const DeuterosResearchSpecialSelectorEon& selector,
    const DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosAmigaPostCopyDescriptorEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!selector.accepted || selector.original_execution_observed || (selector.project != 13 && selector.project != 25)
        || !selector.selector.eon_selected || selector.selector.saved_word != 0 || selector.selector.descriptor != 0xbd
        || !previous.eon_completed || previous.original_execution_observed || previous.saved_word != 0
        || previous.helper_calls != 10 || previous.copied_bytes != 1920 || previous.d6_word != 0xffff
        || previous.stop_before_address != 0x20c58 || !graphics.generation
        || previous.generation != graphics.generation || selector.selector.generation != graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x20a10, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x20c58, 0x24, "3cc1f7a6e7b19947966e380eccda748f676cb084160a8d7ac3e0aa32fc233242")
        || !matches(memory, 0x416b6, 12, "d36e52f85876496cb0123b9c5d4c0ad2bce2b7ecfad168c1c1fe247507060c2d")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || !matches(memory, 0x76e24, 8, "7056103f4df9ff8ed478abed0dd9cffff8385cbd18377665e026c532e9d57d43")
        || read(memory, 0x4229e, 4) != 0x34b2a)
        return reject("Deuteros special Research post-copy lacks its owned clear adjustment or source");
    const auto packet = read(memory, 0x76e28, 4);
    if (read(memory, 0x76e24, 4) != 0x000c8010 || !packet || (*packet >> 30U) != 2
        || ((*packet >> 16U) & 0x3fffU) != 193 || (*packet & 0xffffU) != 0)
        return reject("Deuteros special Research post-copy packet differs");
    const auto destination = graphics.display_base + 0x1540U;
    NativeRuntimeEffectBatch effects{"deuteros-research-special-post-copy-"
        + std::to_string(graphics.generation) + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x416b4, Width::word, 0xbd);
    add(0x410c8, Width::word, 12); add(0x410ca, Width::word, 0x8010);
    add(0x410cc, Width::word, 3); add(0x410ce, Width::word, 16);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned column = 0; column < 6; ++column) {
                const auto at = destination + plane * 0x1f40U + row * 0x28U + column;
                if (!memory.read_linear_range(at, 1)) return reject("Deuteros special Research post-copy destination is unowned");
                add(at, Width::byte, 0);
            }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.checkpoint.generation = graphics.generation;
    result.checkpoint.source = 0x76e24; result.checkpoint.source_cursor = 0x76e2a;
    result.checkpoint.destination = destination; result.checkpoint.output_bytes = 384;
    result.checkpoint.saved_word = 0; result.checkpoint.descriptor = 0xbd;
    result.checkpoint.width = 12; result.checkpoint.height = 0x8010; result.checkpoint.packet_count = 1;
    result.checkpoint.eon_decoded = true; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
