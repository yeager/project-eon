#pragma once

#include "engine/deuteros_amiga_news_post_planar_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsPostPlanarLoopEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t cursor = 0, next_record = 0, dispatch_target = 0, stop_before_address = 0;
    std::uint16_t remaining_counter = 0;
    bool original_execution_observed = false;
};

// The first $396ec iteration uses the zero record at $1c2da. Admit
// only its $3948a return target and the two local control streams.
[[nodiscard]] inline DeuterosAmigaNewsPostPlanarLoopEonResult
advance_deuteros_amiga_news_post_planar_loop(
    const DeuterosAmigaNewsPostPlanarEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsPostPlanarLoopEonResult result;
    const auto code = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || previous.generation != graphics.generation || !graphics.generation
        || previous.stop_before_address != 0x396ca || previous.cleared_address != 0x256c0
        || previous.cleared_bytes != 0x7d00 || read(memory, 0x1f98e, 1) != 1
        || read(memory, 0x1c334, 2) != 0 || read(memory, 0x3940a, 2) != 0
        || read(memory, 0x1f994, 4) != 0x28 || read(memory, 0x1f998, 4) != 0x1f40
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x3941c, 4) != 0x3948a
        || !code(0x396ca, 0x74, "9095821caa096f53ce341cf4983de32aaa49b9ed2ce6ed2ad604be4edc5ff9e6")
        || !code(0x1c2da, 48, "17b0761f87b081d5cf10757ccc89f12be355c70e2e29df288b65b30710dcbcd1")
        || !code(0x39402, 10, "a39f2647ba45de6dcf7a9a61640ad9622de5198bdb658833d04869616e40a8ea")
        || !code(0x3940c, 5, "56aaae4f132e6d04ad0dbe74b6e781c9413f706c0587d9c86a2d89af07bdf9d8")
        || !code(0x39414, 5, "32e6e75673f86bb433d7fe0d5128999dba880acf526ddece623be26e54952e65")
        || !code(0x39454, 0x2a, "39ffe34d16b9b06869aa8e274e5fe1751799bd501642a694d223a99701a0d977")
        || !code(0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !code(0x1fb3a, 0x2e, "a06992ae43c41babc0fbfa06962be8506e75798e4b0e524bfa4c2ad967c65e7b")
        || !code(0x1f9b8, 26, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !code(0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")) {
        result.error = "Deuteros News post-planar loop lacks its owned zero record or controls";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-post-planar-loop-"
        + std::to_string(graphics.generation) + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $39402 positions at (0,0), saves the cursor, then advances
    // eight rows. The selected $39414 stream sets the two masks.
    // Index zero returns immediately through $3948a.
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, 0x25800);
    add(0x1f978, MemoryTransferElementWidth::longword, 0x256c0);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.cursor = 0x25800;
    result.next_record = 0x1c2de;
    result.dispatch_target = 0x3948a;
    result.remaining_counter = 10;
    result.stop_before_address = 0x396ec;
    result.accepted = true;
    return result;
}

} // namespace eon
