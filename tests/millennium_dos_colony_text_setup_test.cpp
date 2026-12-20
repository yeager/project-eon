#include "engine/millennium_dos_colony_text_setup.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    constexpr auto archive = "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    const auto game = eon::extract_verified_asset_by_sha256(argv[1], archive,
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto driver = eon::extract_verified_asset_by_sha256(argv[1], archive,
        "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    assert(game && driver);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ds = 0x5000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-text-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x72b5U, 0x44U}, {0x06c3U, 0x0cU},
             {0x073cU, 0x42U}, {0x0666U, 0x15U}, {0x04efU, 0x2aU}, {0x0131U, 13U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, (*game)[start + i - 0x100U]);
    for (unsigned i = 0; i < driver->size(); ++i) put(ds, i, (*driver)[i]);
    put(0, 0x024c, 0); put(0, 0x024d, 0); put(0, 0x024e, 0); put(0, 0x024f, 0x50);
    put(cs, 0xda05, 4); put(cs, 0xda26, 2); put(cs, 0x6e95, 1);
    put(cs, 0x6e99, 0x84); put(cs, 0x6e9a, 0x13);
    put(cs, 0x1386, 0x2a); put(cs, 0x1387, 0x01);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.cx = 0x71ca;
    prior.next_instruction = 0x7218; prior.next_target = 0x72b5;
    const auto color = begin_millennium_dos_colony_list(*game, memory, prior);
    assert(color);
    assert(!plan_millennium_dos_colony_text_setup(*game, *driver, memory, *color, 0x5001));
    const auto color_effect = plan_millennium_dos_colony_text_setup(*game, *driver, memory, *color, ds);
    assert(color_effect && memory.apply(*color_effect).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x011e) == 15 && memory.read_dos_owned_byte(ds, 0x0024) == 15);
    assert(memory.read_dos_owned_byte(ds, 0x0688) == 0x80 && memory.read_dos_owned_byte(ds, 0x0689) == 0x06);
    const auto position = resume_millennium_dos_colony_list(*game, memory, *color, 0x06c3, 0x72e1);
    assert(position);
    const auto pos_effect = plan_millennium_dos_colony_text_setup(*game, *driver, memory, *position, ds);
    assert(pos_effect && memory.apply(*pos_effect).accepted);
    assert(memory.read_dos_owned_byte(ds, 0x0020) == 0x88
        && memory.read_dos_owned_byte(ds, 0x0021) == 0x11);
    const auto text = resume_millennium_dos_colony_list(*game, memory, *position, 0x073c, 0x72e5);
    assert(text && text->phase == MillenniumDosColonyListPhase::text && text->ax == 0x012a);
    assert(!plan_millennium_dos_colony_text_setup(*game, *driver, memory, *text, ds));
}
