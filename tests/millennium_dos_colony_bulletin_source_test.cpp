#include "engine/millennium_dos_colony_bulletin_source.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(game && bank);
    constexpr std::uint16_t cs = 0x4000, data = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-bulletin-source", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(cs, at, static_cast<std::uint8_t>(value));
        put(cs, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < 0x73; ++i) put(cs, 0xbe3cU + i, (*game)[0xbd3cU + i]);
    for (const unsigned index : {17U, 0x153U}) {
        put(data, index * 2U, (*bank)[index * 2U]);
        put(data, index * 2U + 1U, (*bank)[index * 2U + 1U]);
        const unsigned offset = (*bank)[index * 2U] | (static_cast<unsigned>((*bank)[index * 2U + 1U]) << 8U);
        for (unsigned i = 0; i <= 64 && offset + i < bank->size(); ++i) {
            put(data, offset + i, (*bank)[offset + i]);
            if (!(*bank)[offset + i]) break;
        }
    }
    word(0x0116, data); word(0xda46, 2); word(0xda48, 1065); word(0xda4a, 0x153);
    put(cs, 0xdad7, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = sequence.map_function_five = true;
    const auto plan = plan_millennium_dos_colony_bulletin_source(*game, *bank, memory, sequence, 0);
    assert(plan.accepted && plan.bank == data && plan.name_offset == 1065 && plan.name_size == 5
        && plan.suffix_offset == 0x1c4f && plan.suffix_size == 19 && plan.position == 0x0602
        && plan.colour == 14);
    assert(!plan_millennium_dos_colony_bulletin_source(*game, *bank, memory, sequence, 8).accepted);
    auto detached = sequence; detached.original_execution_observed = true;
    assert(!plan_millennium_dos_colony_bulletin_source(*game, *bank, memory, detached, 0).accepted);
    setup = {"colony-bulletin-corrupt", true, {}};
    put(data, 0x1c4f, 0);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_colony_bulletin_source(*game, *bank, memory, sequence, 0).accepted);
}
