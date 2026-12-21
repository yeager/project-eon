#include "engine/millennium_dos_research_object_list.hpp"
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
        {0xba6cU, 11U}, {0x2810U, 4U}, {0x979eU, 12U}})
        for (unsigned i = 0; i < count; ++i) bytes[start + i] = (*game)[start - 0x100U + i];
    bytes[0xda13] = 5; bytes[0x07d8] = 0;
    NativeRuntimeEffectBatch setup{"research-object-list-fixture", true, {}};
    for (const auto& [at, value] : bytes)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0xb060; prior.next_target = 0x9dd5;
    auto invalid = prior; invalid.next_target = 0x4c89;
    assert(!begin_millennium_dos_research_object_list(*game, invalid, memory).accepted);
    const auto begin = begin_millennium_dos_research_object_list(*game, prior, memory);
    assert(begin.accepted && begin.cursor.target == 0x05f7 && memory.apply(begin.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x972e) == 39);
    assert(detail::millennium_f4_draw_source(*game, memory, cs));
    assert(detail::millennium_f4_draw_word(memory, cs, 0x975c) == 10);
    assert(detail::millennium_f4_draw_word(memory, cs, 0x975e) == 13);
    assert(detail::millennium_f4_draw_word(memory, cs, 0x9760) == 13);
    assert(detail::millennium_f4_draw_word(memory, cs, 0x9ccf) == 0x1508);
    assert(detail::millennium_f4_draw_word(memory, cs, 0x7c13) == 0x0705);
    const auto heading = advance_millennium_dos_research_object_list_heading(
        *game, memory, begin.cursor, 0x05f7, 0x9e30);
    assert(heading.accepted && heading.cursor.target == 0x0666 && heading.cursor.argument == 0xb6);
    assert(!advance_millennium_dos_research_object_list_heading(
        *game, memory, begin.cursor, 0x0666, 0x9e30).accepted);
}
