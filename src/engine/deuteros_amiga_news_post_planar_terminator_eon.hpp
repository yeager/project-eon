#pragma once

#include "engine/deuteros_amiga_news_post_planar_loop_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsPostPlanarTerminatorEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t records_completed = 0, stop_before_address = 0;
    bool original_execution_observed = false;
};

// The remaining eleven zero records repeat the same local controls and
// index-zero RTS. Each iteration restores A0/D7, skips eight bytes and
// executes DBRA. The final zero bytes clear the two flags before $2e3f2.
[[nodiscard]] inline DeuterosAmigaNewsPostPlanarTerminatorEonResult
advance_deuteros_amiga_news_post_planar_terminator(
    const DeuterosAmigaNewsPostPlanarLoopEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsPostPlanarTerminatorEonResult result;
    const auto code = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!previous.accepted || previous.original_execution_observed || !previous.selection_sequence
        || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x396ec || previous.next_record != 0x1c2de
        || previous.remaining_counter != 10 || previous.dispatch_target != 0x3948a
        || previous.cursor != 0x25800 || read(memory, 0x1f974, 4) != 0x25800
        || read(memory, 0x1f978, 4) != 0x256c0 || read(memory, 0x1f98e, 1) != 1
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x3940a, 2) != 0
        || read(memory, 0x1c334, 2) != 0 || read(memory, 0x3941c, 4) != 0x3948a
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || !code(0x396ca, 0x74, "9095821caa096f53ce341cf4983de32aaa49b9ed2ce6ed2ad604be4edc5ff9e6")
        || !code(0x1c2de, 44, "85759b3811ff7dc47b03792ac85317be51431a3f9e01dcafce317ed736a391b0")
        || !code(0x39402, 10, "a39f2647ba45de6dcf7a9a61640ad9622de5198bdb658833d04869616e40a8ea")
        || !code(0x3940c, 5, "56aaae4f132e6d04ad0dbe74b6e781c9413f706c0587d9c86a2d89af07bdf9d8")
        || !code(0x39414, 5, "32e6e75673f86bb433d7fe0d5128999dba880acf526ddece623be26e54952e65")
        || !code(0x39454, 0x2a, "39ffe34d16b9b06869aa8e274e5fe1751799bd501642a694d223a99701a0d977")
        || !code(0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !code(0x1fb3a, 0x2e, "a06992ae43c41babc0fbfa06962be8506e75798e4b0e524bfa4c2ad967c65e7b")
        || !code(0x1f9b8, 26, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !code(0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")) {
        result.error = "Deuteros News remaining loop lacks its owned zero records or controls";
        return result;
    }
    // The local loop only reassigns the same cursor and masks. No glyph
    // or other dispatch is reached for the verified zero records.
    const auto applied = memory.apply({"deuteros-news-post-planar-terminator-"
        + std::to_string(graphics.generation) + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939e},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x25800U + 11U * 0x140U}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.records_completed = 12;
    result.stop_before_address = 0x39738;
    result.accepted = true;
    return result;
}

} // namespace eon
