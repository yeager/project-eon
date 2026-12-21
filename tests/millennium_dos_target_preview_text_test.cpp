#include "engine/millennium_dos_target_preview_text.hpp"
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
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"target-preview-text-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xb7bcU, 0x7dU}, {0xb0a8U, 0x18U},
             {0x0666U, 0x1cU}, {0x4d36U, 0x10U}, {0x0700U, 0x15U}, {0x05c2U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start - 0x100U + i]);
    put(0xada6, 9); put(0xada7, 0);
    const unsigned distance = (365U + 2U) * 24U + 3U;
    put(0xada4, static_cast<std::uint8_t>(distance)); put(0xada5, static_cast<std::uint8_t>(distance >> 8U));
    put(0x0107, 0); put(0x0108, 0xa0); put(0x010a, 0x20); put(0x010b, 0);
    put(0x010c, 0); put(0x010d, 0x60); put(0xda05, 4);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true; prior.map_navigation = true;
    prior.next_instruction = 0xb0bc; prior.next_target = 0xb7bc;
    const MillenniumDosResearchSavedScreen saved{1, 0x6000, 0x20};
    const auto plan = plan_millennium_dos_target_preview_text(*game, prior, memory, saved);
    assert(plan.accepted && plan.next_instruction == 0xb839 && plan.calls.size() == 14);
    assert(plan.calls[5].argument == 9 && plan.calls[7].argument == 1);
    assert(plan.calls[9].target == 0x6f6 && plan.calls[9].argument == 2);
    assert(plan.calls[11].target == 0x700 && plan.calls[11].argument == 3);
    assert(!plan_millennium_dos_target_preview_text(*game, prior, memory, {2, 0x6000, 0x20}).accepted);
}
