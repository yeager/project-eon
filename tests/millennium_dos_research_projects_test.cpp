#include "engine/millennium_dos_research_projects.hpp"
#include "engine/millennium_dos_research_entry.hpp"
#include "engine/millennium_dos_research_return.hpp"

#include <cassert>

void test_millennium_dos_research_screen(std::span<const std::uint8_t> game);
void test_millennium_dos_research_object_entry(std::span<const std::uint8_t> game);

static void test_research_return(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-return-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xb839U, 0x35U}, {0xb88aU, 0x29U},
             {0xae28U, 0x12U}, {0x0b1bU, 0x1fU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda13, 5); put(0xda1e, 5); put(0x07d8, 0);
    put(0x75ae, 3); put(0x75ac, 0x6e); put(0x75ad, 0xb8); put(0x75a8, 0);
    put(0x740f, 4); put(0x7410, 0x20); put(0x7411, 0x30); put(0x7412, 2);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.next_instruction = 0xb894; prior.next_target = 0xae28;
    const auto bounds = advance_millennium_dos_research_cursor_bounds(game, prior, memory);
    assert(bounds.accepted && bounds.checkpoint.next_instruction == 0xb894 && !bounds.checkpoint.next_target);
    assert(memory.apply(bounds.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x07e4) == 0x6e);
    assert(memory.read_dos_owned_byte(cs, 0x07e5) == 2);
    assert(memory.read_dos_owned_byte(cs, 0x07e6) == 0x88);
    const auto restored = finish_millennium_dos_research_map_restore(game, bounds.checkpoint, memory);
    assert(restored.accepted && restored.checkpoint.next_instruction == 0xb0a5);
    assert(memory.apply(restored.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x75ae) == 4);
    assert(memory.read_dos_owned_byte(cs, 0x75ac) == 0x20);
    assert(memory.read_dos_owned_byte(cs, 0x75ad) == 0x30);
    assert(memory.read_dos_owned_byte(cs, 0x75a8) == 2);
    assert(memory.read_dos_owned_byte(cs, 0xda1e) == 7);
    assert(!finish_millennium_dos_research_map_restore(game, bounds.checkpoint, memory).accepted);
}

static void test_research_entry(std::span<const std::uint8_t> game) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, objects = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-entry-source", true, {}};
    const auto put = [&](std::uint16_t segment, std::uint16_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t at, std::uint16_t value) {
        put(cs, at, static_cast<std::uint8_t>(value));
        put(cs, static_cast<std::uint16_t>(at + 1U), static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb075U, 0x33U}, {0xb88aU, 0x29U},
             {0xb85aU, 0x14U}, {0xb055U, 0x16U}, {0x2810U, 4U}})
        for (unsigned i = 0; i < count; ++i)
            put(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    put(cs, 0xda13, 5); put(cs, 0xda1e, 5); put(cs, 0x07d8, 0);
    word(0x9726, 2); word(0x972a, 0x2aa6); word(0x972e, 39); word(0x972c, 0x2ac2);
    word(0x2ac4, 0x42); word(0xda2a, 0x1000); word(0x0114, objects);
    put(objects, 0x100e, 0x42);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.next_instruction = 0xb078;
    const auto entry = advance_millennium_dos_research_entry(game, prior, memory);
    assert(entry.accepted && entry.checkpoint.next_instruction == 0xb0a5
        && entry.checkpoint.next_target == 0xb88a && entry.checkpoint.ax == 0x1000);
    setup = {"test-research-entry-mismatch", true, {}};
    put(objects, 0x100e, 0x43);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_research_entry(game, prior, memory).accepted);
    prior.next_instruction = 0xb075;
    assert(!advance_millennium_dos_research_entry(game, prior, memory).accepted);
}


void test_millennium_dos_research_projects(std::span<const std::uint8_t> game) {
    test_millennium_dos_research_screen(game);
    test_millennium_dos_research_object_entry(game);
    using namespace eon;
    test_research_return(game);
    constexpr std::uint16_t segment = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-project-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value));
        put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < 0x38U; ++i) put(0x9eceU + i, game[0x9dceU + i]);
    // Controlled owned state uses the original mode-one list layout and source
    // selection convention. No original media is written.
    constexpr std::uint16_t ordinal = 2;
    constexpr std::uint16_t record = 0x281cU + (ordinal - 1U) * 0x1cU;
    put(0xda13, 1);
    word(0xda20, 0x12cc); word(0x9726, ordinal); word(0x972a, 0x281c);
    word(0x972c, record); word(0x972e, 5); put(record + 7U, 17);
    assert(memory.apply(setup).accepted);
    const auto selected = select_millennium_dos_research_project(game, memory, segment, 0x9ebc, 0x9edb);
    assert(selected.accepted && selected.next_instruction == 0x7e4d
        && selected.project == record - 0x281cU + 1U && selected.progress == 17);
    assert(memory.apply(selected.effects).accepted);
    assert(memory.read_dos_owned_byte(segment, 0x12fa) == static_cast<std::uint8_t>(selected.project));
    assert(memory.read_dos_owned_byte(segment, 0x12ff) == 17);
    assert(!select_millennium_dos_research_project(game, memory, segment, 0x9ebc, 0x9eda).accepted);
    setup = {"test-research-project-detached-record", true, {}};
    word(0x972c, record + 1U);
    assert(memory.apply(setup).accepted);
    assert(!select_millennium_dos_research_project(game, memory, segment, 0x9ebc, 0x9edb).accepted);
    setup = {"test-research-project-clear", true, {}};
    word(0x9726, 0);
    assert(memory.apply(setup).accepted);
    const auto clear = select_millennium_dos_research_project(game, memory, segment, 0x9ebc, 0x9edb);
    assert(clear.accepted && clear.project == 0 && clear.progress == 0);
    assert(memory.apply(clear.effects).accepted);
    setup = {"test-research-project-detached-code", true, {}};
    put(0x9edb, static_cast<std::uint8_t>(game[0x9ddbU] ^ 1U));
    assert(memory.apply(setup).accepted);
    assert(!select_millennium_dos_research_project(game, memory, segment, 0x9ebc, 0x9edb).accepted);
    test_research_entry(game);
}
