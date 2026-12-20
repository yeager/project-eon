#include "engine/millennium_dos_colony_allocation.hpp"
#include "engine/millennium_dos_colony_record.hpp"
#include "engine/millennium_dos_colony_record_return.hpp"
#include "engine/millennium_dos_colony_arrival.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(game && bank);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-allocation-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned at = 0xb509; at < 0xb536; ++at) put(at, (*game)[at - 0x100U]);
    put(0x2aa6 + 9, 0); put(0x2aa6 + 7, 0x65); put(0xda26, 1); put(0xda3b, 1); put(0xda3c, 0);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xb529;
    const auto step = advance_millennium_dos_colony_allocation_count(*game, memory, prior, 0x2aa6);
    assert(step.accepted && step.checkpoint.next_instruction == 0xb536 && step.checkpoint.ax == 2);
    assert(memory.apply(step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda26) == 2);
    assert(memory.read_dos_owned_byte(cs, 0xda3b) == 1);
    assert(memory.read_dos_owned_byte(cs, 0xda3c) == 0);
    assert(!advance_millennium_dos_colony_allocation_count(*game, memory, prior, 0x2aa7).accepted);
    auto detached = prior;
    detached = prior; detached.original_execution_observed = true;
    assert(!advance_millennium_dos_colony_allocation_count(*game, memory, detached, 0x2aa6).accepted);
    auto damaged = *game; damaged[0] ^= 1U;
    assert(!advance_millennium_dos_colony_allocation_count(damaged, memory, prior, 0x2aa6).accepted);
    setup = {"colony-allocation-limit", true, {}};
    put(0xda26, 28); assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_colony_allocation_count(*game, memory, prior, 0x2aa6).accepted);

    // Controlled owned command and colony data, using the original code
    // and pointer table. The count and record services run in order.
    NativeRuntimeMemory record_memory;
    setup = {"colony-record-source", true, {}};
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(at, static_cast<std::uint8_t>(value)); put(at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned at = 0xb509; at < 0xb5c6; ++at) put(at, (*game)[at - 0x100U]);
    for (const auto& [start, size] : {std::pair{0xb371U, 0x40U}, {0xb4b3U, 0x56U}, {0x9549U, 0x31U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, (*game)[start - 0x100U + i]);
    word(0x0112, 4); word(0x0114, 0x6000);
    word(0x27c6, static_cast<std::uint16_t>((*game)[0x26c6] | ((*game)[0x26c7] << 8U)));
    put(0x2aad, 0); put(0x2aaf, 3); put(0x2b01, 0); word(0x2ab0, 0x1234);
    put(0xda26, 1); word(0xda3b, 0); word(0xda27, 1); put(0x93bb, 0x80);
    for (unsigned i = 0; i < 0x7f; ++i) put(0x1384U + i, 0);
    for (unsigned i = 0; i < 15; ++i) put(0x97c2U + 3U * 16U + i, static_cast<std::uint8_t>(i + 1U));
    const auto object_byte = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 4U + at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    object_byte(0, 6); object_byte(0x0d, 7); object_byte(0x0e, 0x11);
    object_byte(0x1a, 14); object_byte(0x1b, 0);
    object_byte(0x18, 0x56); object_byte(0x1c, 0xda); object_byte(0x1d, 0x17); object_byte(0x4b, 0x80);
    assert(record_memory.apply(setup).accepted);
    prior = {}; prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.next_instruction = 0xb371; prior.si = 4; prior.research_timer_phase = 7;
    prior.status_update_dispatch = prior.status_update_selector_one = true;
    auto other_category = record_memory;
    NativeRuntimeEffectBatch category_setup{"colony-other-category", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x2aaf}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 32},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x2e2d}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
    assert(other_category.apply(category_setup).accepted);
    const auto high_ax = prepare_millennium_dos_colony_arrival(*game, other_category, prior);
    assert(high_ax.accepted && high_ax.checkpoint.ax == 0x365);
    assert(other_category.apply(high_ax.effects).accepted);
    assert(other_category.read_dos_owned_byte(cs, 0x2e2d) == 0x65);
    const auto arrival = prepare_millennium_dos_colony_arrival(*game, record_memory, prior);
    assert(arrival.accepted && arrival.checkpoint.next_instruction == 0xb529);
    auto invalid_arrival = prior; invalid_arrival.si = 5;
    assert(!prepare_millennium_dos_colony_arrival(*game, record_memory, invalid_arrival).accepted);
    assert(record_memory.apply(arrival.effects).accepted);
    assert(record_memory.read_dos_owned_byte(0x6000, 4) == 0);
    assert(record_memory.read_dos_owned_byte(cs, 0x93bb) == 0);
    assert(record_memory.read_dos_owned_byte(cs, 0xda27) == 0);
    assert(record_memory.read_dos_owned_byte(cs, 0x2afa + 7U) == 0x65);
    assert(record_memory.read_dos_owned_byte(cs, 0x2aad) == 0);
    const auto count = advance_millennium_dos_colony_allocation_count(*game, record_memory, arrival.checkpoint, 0x2aa6);
    assert(count.accepted && record_memory.apply(count.effects).accepted);
    const auto record = initialize_millennium_dos_colony_record(*game, record_memory, count.checkpoint, 0x2aa6);
    assert(record.accepted && record.checkpoint.next_instruction == 0xb5c6
        && record.checkpoint.next_target == 0xbcf4 && record.checkpoint.ax == 3);
    auto updated = record_memory;
    assert(updated.apply(record.effects).accepted);
    assert(updated.read_dos_owned_byte(cs, 0x2aae) == 2);
    assert(updated.read_dos_owned_byte(cs, 0x1384) == 3);
    assert(updated.read_dos_owned_byte(cs, 0x1386) == 0x11);
    assert(updated.read_dos_owned_byte(cs, 0x138d) == 0x56);
    assert(updated.read_dos_owned_byte(cs, 0x138e) == 0x80);
    assert(updated.read_dos_owned_byte(cs, 0x139a) == 0x34);
    assert(updated.read_dos_owned_byte(cs, 0x139b) == 0x12);
    assert(updated.read_dos_owned_byte(cs, 0x1402) == 1);
    for (unsigned i = 0; i < 15; ++i) {
        assert(updated.read_dos_owned_byte(cs, 0x13e2U + 2U * i) == i + 1U);
        assert(updated.read_dos_owned_byte(cs, 0x13e3U + 2U * i) == 0);
    }
    assert(!initialize_millennium_dos_colony_record(*game, record_memory, count.checkpoint, 0x2ac2).accepted);
    auto detached_record = count.checkpoint; detached_record.next_instruction = 0xb53a;
    assert(!initialize_millennium_dos_colony_record(*game, record_memory, detached_record, 0x2aa6).accepted);

    setup = {"colony-sound-source", true, {}};
    for (const auto& [start, size] : {std::pair{0xb386U, 0x0aU}, {0xb5c6U, 0x1aU},
             {0xbcadU, 0x18U}, {0xbcc5U, 0x2fU}, {0xbcf4U, 0x38U},
             {0xbdaaU, 0x17U}, {0xbd2cU, 0x19U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, (*game)[start - 0x100U + i]);
    word(0x0116, 0x7000); put(0xda41, 0); put(0xdad7, 6); put(0xdb25, 4);
    for (unsigned i = 0; i < 0x2a; ++i) put(0xda6fU + i, static_cast<std::uint8_t>(i));
    for (unsigned i = 0; i < 2; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x7000, 0x22U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, (*bank)[0x22U + i]});
    for (unsigned i = 0; i < 4; ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x6000, 0x14U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0xaa});
    assert(updated.apply(setup).accepted);
    const auto sound_return = return_millennium_dos_colony_record_sound(*game, *bank, updated, record.checkpoint);
    assert(sound_return.accepted && sound_return.checkpoint.next_instruction == 0xb38c
        && !sound_return.checkpoint.next_target);
    auto returned = updated;
    assert(returned.apply(sound_return.effects).accepted);
    assert(returned.read_dos_owned_byte(cs, 0xda41) == 1);
    assert(returned.read_dos_owned_byte(cs, 0xdad7) == 7);
    assert(returned.read_dos_owned_byte(cs, 0xda46) == 2);
    assert(returned.read_dos_owned_byte(cs, 0xda48) == (*bank)[0x22]);
    assert(returned.read_dos_owned_byte(cs, 0xda49) == (*bank)[0x23]);
    assert(returned.read_dos_owned_byte(cs, 0xda4a) == 0x53);
    assert(returned.read_dos_owned_byte(cs, 0xda75) == 0);
    assert(returned.read_dos_owned_byte(cs, 0xdb25) == 3);
    for (unsigned i = 0; i < 4; ++i) assert(returned.read_dos_owned_byte(0x6000, 0x14U + i) == 0);
    auto wrong_sound = record.checkpoint; ++wrong_sound.ax;
    assert(!return_millennium_dos_colony_record_sound(*game, *bank, updated, wrong_sound).accepted);
    auto wrong_bank = *bank; wrong_bank[0] ^= 1U;
    assert(!return_millennium_dos_colony_record_sound(*game, wrong_bank, updated, record.checkpoint).accepted);
}
