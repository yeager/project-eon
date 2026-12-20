#include "engine/millennium_dos_industry_panel_prefix.hpp"
#include "engine/millennium_dos_industry_panel_detail.hpp"
#include "engine/millennium_dos_native_process.hpp"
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
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-industry-source", true, {}};
    for (unsigned at = 0x7521; at < 0x7597; ++at)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, (*game)[at - 0x100U]});
    setup.effects.push_back({setup.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0});
    for (const auto& [at, value] : {std::pair{0xda17U, 3U}, {0xda18U, 0x1234U}, {0x05caU, 0x5678U},
             {0xda27U, 0x4321U}, {0xda26U, 7U}, {0xda35U, 0x4321U}, {0xda37U, 0x1234U}})
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            at == 0xda17 || at == 0xda26 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(value)});
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint caller;
    caller.generation = 1; caller.game_segment = cs; caller.cx = 0x7521;
    caller.next_instruction = 0x76e8; caller.next_target = 0x7521;
    const auto rectangle = advance_millennium_dos_industry_panel_prefix(*game, memory, caller);
    assert(rectangle.accepted && rectangle.checkpoint.map_navigation
        && rectangle.checkpoint.next_instruction == 0x752e
        && rectangle.checkpoint.next_target == 0x4d2c && rectangle.checkpoint.ax == 0x1d);
    const auto position = advance_millennium_dos_industry_panel_prefix(*game, memory, rectangle.checkpoint);
    assert(position.accepted && position.checkpoint.next_instruction == 0x7534
        && position.checkpoint.next_target == 0x073c && position.checkpoint.ax == 0x612);
    const auto title = advance_millennium_dos_industry_panel_prefix(*game, memory, position.checkpoint);
    assert(title.accepted && title.checkpoint.next_instruction == 0x753a
        && title.checkpoint.next_target == 0x0666 && title.checkpoint.ax == 0x12a);
    const auto label = advance_millennium_dos_industry_panel_prefix(*game, memory, title.checkpoint);
    assert(label.accepted && label.checkpoint.next_instruction == 0x754a
        && label.checkpoint.ax == 0x1a5 && label.checkpoint.industry_panel_saved_bx == 0x5678);
    const auto number = advance_millennium_dos_industry_panel_prefix(*game, memory, label.checkpoint);
    assert(number.accepted && number.checkpoint.next_instruction == 0x7550
        && number.checkpoint.next_target == 0x06e2 && number.checkpoint.ax == 0x1234);
    auto prior = caller;
    for (const auto& next : {rectangle.checkpoint, position.checkpoint, title.checkpoint,
             label.checkpoint, number.checkpoint}) {
        assert(is_millennium_dos_industry_panel_prefix_transition(prior, next));
        auto wrong = next; ++wrong.generation;
        assert(!is_millennium_dos_industry_panel_prefix_transition(prior, wrong));
        prior = next;
    }
    assert(!advance_millennium_dos_industry_panel_detail(*game, memory, number.checkpoint).accepted);
    auto detail = advance_millennium_dos_industry_panel_detail(*game, memory, number.checkpoint, 0x2345);
    assert(detail.accepted && detail.effects.effects.size() == 1
        && is_millennium_dos_industry_panel_detail_transition(number.checkpoint, detail.checkpoint));
    assert(memory.apply(detail.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0x45
        && memory.read_dos_owned_byte(cs, 0x05cb) == 0x23);
    prior = detail.checkpoint;
    for (unsigned step = 0; step < 16 && prior.next_instruction != 0x76e9; ++step) {
        detail = advance_millennium_dos_industry_panel_detail(*game, memory, prior);
        assert(detail.accepted && is_millennium_dos_industry_panel_detail_transition(prior, detail.checkpoint));
        auto wrong = detail.checkpoint; ++wrong.generation;
        assert(!is_millennium_dos_industry_panel_detail_transition(prior, wrong));
        assert(detail.effects.effects.empty());
        prior = detail.checkpoint;
    }
    assert(prior.next_instruction == 0x76e9 && prior.next_target == 0x0b76
        && prior.industry_panel_saved_word == 0x1234);
    auto detached = rectangle.checkpoint; detached.ax = 0;
    assert(!advance_millennium_dos_industry_panel_prefix(*game, memory, detached).accepted);
    setup = {"test-industry-guard", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(setup).accepted);
    const auto guarded = advance_millennium_dos_industry_panel_prefix(*game, memory, caller);
    assert(guarded.accepted && guarded.checkpoint.next_instruction == 0x76e9
        && guarded.checkpoint.next_target == 0x0b76);
    assert(is_millennium_dos_industry_panel_prefix_transition(caller, guarded.checkpoint));
}
