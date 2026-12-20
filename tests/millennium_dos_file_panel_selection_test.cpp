#include "engine/millennium_dos_file_panel_selection.hpp"
#include "engine/millennium_dos_file_panel_slot_request.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory base;
    NativeRuntimeEffectBatch setup{"file-selection-original-code", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7610U, 0xbfU}, {0x75c8U, 0x2bU},
             {0x09faU, 0x51U}, {0x0a4bU, 0x98U}, {0x2fbfU, 0x50U}, {0x3207U, 0x60U},
             {0x7511U, 0x10U}, {0x76cfU, 0x21U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start + i - 0x100U]);
    for (const auto& [at, value] : {std::pair{0x07d9U, 1U}, {0x07f9U, 0U},
             {0xda3aU, 0U}, {0x75a6U, 7U}, {0x75a7U, 0x32U}, {0x75a8U, 12U},
             {0x75aeU, 0U}, {0x75a9U, 0U}, {0x75aaU, 0U}, {0x75abU, 0U}, {0x6e92U, 0U},
             {0x07e2U, 0U}, {0x07e3U, 0U}, {0x07e4U, 0x80U}, {0x07e5U, 2U},
             {0x07e6U, 0U}, {0x07e7U, 0U}, {0x07e8U, 0xbfU}, {0x07e9U, 0U}})
        put(at, static_cast<std::uint8_t>(value));
    assert(base.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint idle;
    idle.generation = 1; idle.game_segment = cs; idle.eon_owned = true;
    idle.next_instruction = 0x760f; idle.next_target = 0x7610;
    for (unsigned mode = 0; mode < 2; ++mode) for (unsigned slot = 1; slot <= 4; ++slot) {
        auto memory = base;
        setup = {"file-selection-cursor", true, {}};
        const unsigned x = mode ? 32U : 4U, y = 60U + slot * 8U;
        put(0x07da, static_cast<std::uint8_t>(x * 4U)); put(0x07db, 0);
        put(0x07dc, static_cast<std::uint8_t>(y)); put(0x07dd, 0);
        assert(memory.apply(setup).accepted);
        const auto hover = advance_millennium_dos_file_panel_selection(
            *game, idle, memory, MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                static_cast<std::uint16_t>(y), 0});
        assert(hover.accepted && hover.checkpoint.map_hover_phase == 1
            && memory.apply(hover.effects).accepted);
        // A callback pointer alone cannot authorize a different slot.
        auto detached = memory;
        setup = {"file-selection-detached-context", true, {}};
        put(0xda13, static_cast<std::uint8_t>(slot == 4 ? 1 : slot + 1U));
        assert(detached.apply(setup).accepted);
        const auto detached_revision = detached.revision();
        assert(!advance_millennium_dos_file_panel_selection(*game, idle, detached,
            MillenniumDosMouseState{0, 0, 1}).accepted);
        assert(detached.revision() == detached_revision);
        // The text service and cursor loop return to $7610 before the press.
        const auto click = advance_millennium_dos_file_panel_selection(*game, idle, memory,
            MillenniumDosMouseState{0, 0, 1});
        assert(click.accepted && click.checkpoint.map_navigation
            && click.checkpoint.next_instruction == 0x76dc
            && click.checkpoint.cx == (mode ? 0x7511 : 0x7519));
        assert(memory.apply(click.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda13) == slot);
        auto called = click.checkpoint; called.next_instruction = 0x76e8; called.next_target = called.cx;
        setup = {"file-selection-hidden-cursor", true, {}};
        put(0x07d8, 0); assert(memory.apply(setup).accepted);
        const auto callback = begin_millennium_dos_file_panel_slot(*game, memory, called);
        assert(callback && callback->slot == slot && callback->load == !mode);
    }
    setup = {"file-selection-damaged-list", true, {}};
    put(0x321f, 0); assert(base.apply(setup).accepted);
    assert(!advance_millennium_dos_file_panel_selection(*game, idle, base,
        MillenniumDosMouseState{32, 68, 0}).accepted);
}
