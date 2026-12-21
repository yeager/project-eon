#include "engine/millennium_dos_research_completion.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000, project = 0x71;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"unassigned-research-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](unsigned at, std::uint16_t value) {
        put(cs, at, static_cast<std::uint8_t>(value));
        put(cs, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x88a5U, 0x69U}, {0x891cU, 12U},
             {0x89f1U, 0x35U}, {0x8a49U, 0x43U}, {0x8b09U, 0x4bU}, {0x8c56U, 0x1aU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start - 0x100U + i]);
    word(0x1302, project); put(cs, 0x1306, 100); word(0xda22, 0x12cc);
    word(0x12ce, 0x11); word(0xdb00, 0); word(0xdb02, 0);
    word(0x0112, 0x1000); word(0x0114, pool); word(0xda27, 0);
    put(cs, 0x281bU + project, 5); put(cs, 0x281bU + project + 6U, 100);
    put(cs, 0x281bU + project + 0x19U, 0);
    put(cs, 0xdb1cU + 0x11U - 8U, 0); put(cs, 0xdad0, 0);
    for (unsigned i = 0; i < 4; ++i) put(cs, 0x93bbU + i, 0);
    for (unsigned i = 0; i < 3; ++i) put(cs, 0xdb19U + i, 0);
    for (unsigned i = 0; i < 0x50; ++i) put(pool, 0x1000U + i, 0xa5);
    assert(memory.apply(setup).accepted);
    MillenniumDosResearchCompletion request;
    request.accepted = true; request.generation = 1; request.segment = cs;
    request.project = project; request.next_instruction = 0x88a5;
    const auto output = finish_millennium_dos_research_secondary_output(*game, memory, request);
    assert(output.accepted && output.next_instruction == 0x890b);
    auto completed = memory;
    assert(completed.apply(output.effects).accepted);
    assert(completed.read_dos_owned_byte(cs, 0xdad0) == 1);
    assert(completed.read_dos_owned_byte(pool, 0x1002) == 0);
    assert(completed.read_dos_owned_byte(pool, 0x1003) == 0);
    assert(completed.read_dos_owned_byte(pool, 0x100e) == 0x11);
    assert(completed.read_dos_owned_byte(pool, 0x101a) == 6);
    setup = {"unassigned-research-invalid", true, {}};
    word(0xdb02, 1);
    assert(memory.apply(setup).accepted);
    assert(!finish_millennium_dos_research_secondary_output(*game, memory, request).accepted);
}
