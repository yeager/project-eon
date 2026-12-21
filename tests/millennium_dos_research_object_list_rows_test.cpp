#include "engine/millennium_dos_research_object_list_schedule.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>
#include <map>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    std::map<unsigned, std::uint8_t> bytes;
    for (const auto& [start, count] : {std::pair{0xb060U, 0x0bU}, {0x9dd5U, 0xd2U},
        {0xba6cU, 11U}, {0x2810U, 4U}, {0x979eU, 12U}, {0x9730U, 7U}, {0x2aa6U, 39U * 0x1cU}})
        for (unsigned i = 0; i < count; ++i) bytes[start + i] = (*game)[start - 0x100U + i];
    bytes[0xda13] = 5; bytes[0x07d8] = 0;
    for (unsigned i = 0; i < 39; ++i) {
        bytes[0x2aa8U + i * 0x1cU] = static_cast<std::uint8_t>(i);
        bytes[0x2aa9U + i * 0x1cU] = 1;
    }
    NativeRuntimeEffectBatch setup{"research-object-rows-fixture", true, {}};
    for (const auto& [at, value] : bytes)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0xb060; prior.next_target = 0x9dd5;
    auto begin = begin_millennium_dos_research_object_list(*game, prior, memory);
    assert(begin.accepted && memory.apply(begin.effects).accepted);
    auto step = advance_millennium_dos_research_object_list_heading(*game, memory, begin.cursor, 0x05f7, 0x9e30);
    assert(step.accepted);
    auto cursor = step.cursor;
    unsigned rows = 0;
    while (cursor.call != MillenniumDosF4DrawCall::wait) {
        // Supply each completed call boundary to exercise the scheduler.
        const auto next = advance_millennium_dos_research_object_list_rows(
            *game, memory, cursor, cursor.target, cursor.return_instruction);
        assert(next.accepted);
        if (next.cursor.call == MillenniumDosF4DrawCall::template_stream) ++rows;
        if (!next.effects.effects.empty()) assert(memory.apply(next.effects).accepted);
        cursor = next.cursor;
    }
    assert(rows == 39 && memory.read_dos_owned_byte(cs, 0xda1e) == 1);
    const auto done = advance_millennium_dos_research_object_list_rows(*game, memory, cursor, 0x0b76, 0x9ea6);
    assert(done.accepted && memory.apply(done.effects).accepted);
    auto effects = done.effects;
    assert(schedule_millennium_dos_research_object_list(prior, done.cursor, memory, effects));
    assert(prior.next_instruction == 0x75f3 && !prior.next_target);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 5);
    assert(!advance_millennium_dos_research_object_list_rows(*game, memory, cursor, 0x0666, 0x9ea6).accepted);
}
