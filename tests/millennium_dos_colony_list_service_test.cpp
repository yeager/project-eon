#include "engine/millennium_dos_colony_list_service.hpp"
#include "engine/millennium_dos_colony_indexed_text.hpp"
#include "engine/millennium_dos_colony_list_input.hpp"
#include "engine/millennium_dos_f4_keyboard_poll.hpp"
#include "engine/millennium_dos_native_process.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto save = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7");
    const auto bank = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    assert(game && save && bank);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"colony-list-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x72b5U, 0x44U}, {0x06c3U, 0x0cU},
             {0x073cU, 0x42U}, {0x0666U, 0x15U}, {0x7256U, 0x5fU},
             {0x09faU,0x51U},{0x0a4bU,0x98U},{0x723bU,0x1bU}})
        for (unsigned i = 0; i < count; ++i) put(start + i, (*game)[start + i - 0x100U]);
    // Controlled list length exercises the column wrap. Record text words
    // come from the supplied reference save's verified $12cc block.
    constexpr unsigned count = 11;
    put(0xda26, count + 1); put(0x6e95, count);
    for (unsigned i = 0; i < count; ++i) {
        const unsigned record = 0x1384U + i * 0xc0U;
        put(0x6e99U + i * 2U, static_cast<std::uint8_t>(record));
        put(0x6e9aU + i * 2U, static_cast<std::uint8_t>(record >> 8U));
        const unsigned source = 0x0b9cU + record + 2U - 0x12ccU;
        put(record + 2U, (*save)[source]); put(record + 3U, (*save)[source + 1U]);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.cx = 0x71ca;
    auto key_memory=memory;
    setup={"colony-keyboard",true,{}};
    put(0x07d9,1); put(0x07f9,1); put(0x6e98,1); put(0x6e93,0xff);
    put(0x09f0,1); put(0x09f1,0); put(0x07de,4); put(0x07df,0);
    put(0x07e0,0x38); put(0x07e1,0); put(0x2f23,0); put(0x2f36,0);
    assert(key_memory.apply(setup).accepted);
    auto key_call=prior; key_call.next_instruction=0x760f; key_call.next_target=0x7256;
    const auto key_poll=poll_millennium_dos_keyboard(*game,key_call,key_memory,false);
    assert(key_poll.accepted && key_memory.apply(key_poll.effects).accepted);
    const auto key_hover=poll_millennium_dos_colony_list(*game,key_memory,key_call,{key_poll.x,key_poll.y,0});
    assert(key_hover && key_hover->action==MillenniumDosColonyListInput::Action::preview && key_hover->index==0);
    auto key_release=key_call; key_release.next_instruction=0x7241; key_release.next_target=0x09fa;
    setup={"colony-key-held",true,{}}; put(0x2f23,1); put(0x09f0,1);
    assert(key_memory.apply(setup).accepted);
    const auto held=poll_millennium_dos_keyboard(*game,key_release,key_memory,false);
    assert(held.accepted && held.left && key_memory.apply(held.effects).accepted);
    setup={"colony-key-released",true,{}}; put(0x2f23,0); put(0x09f0,1);
    assert(key_memory.apply(setup).accepted);
    const auto released=poll_millennium_dos_keyboard(*game,key_release,key_memory,false);
    assert(released.accepted && !released.left);
    prior.next_instruction = 0x7218; prior.next_target = 0x72b5;
    auto cursor = begin_millennium_dos_colony_list(*game, memory, prior);
    assert(cursor && cursor->count == count);
    for (unsigned i = 0; i < count; ++i) {
        assert(cursor->phase == MillenniumDosColonyListPhase::color);
        assert(cursor->ax == ((7U + i % 10U) % 2U ? 15 : 14));
        assert(!resume_millennium_dos_colony_list(*game, memory, *cursor, 0x073c, 0x72e1));
        setup = {"colony-color-return-" + std::to_string(i), true, {}};
        put(0x011e, static_cast<std::uint8_t>(cursor->ax)); assert(memory.apply(setup).accepted);
        cursor = resume_millennium_dos_colony_list(*game, memory, *cursor, 0x06c3, 0x72e1);
        assert(cursor && cursor->ax == (((7U + i % 10U) << 8U) | (4U + 12U * (i / 10U))));
        cursor = resume_millennium_dos_colony_list(*game, memory, *cursor, 0x073c, 0x72e5);
        assert(cursor && cursor->phase == MillenniumDosColonyListPhase::text);
        if (i == 0) {
            // Admit only the pointer and stream referenced by the actual
            // reference record, using the original bank as the source.
            constexpr std::uint16_t data = 0x6000;
            setup = {"colony-indexed-source", true, {}};
            put(0x0116, data & 255U); put(0x0117, data >> 8U); put(0x05c8, 0);
            assert(memory.apply(setup).accepted);
            setup = {"colony-indexed-bank", true, {}};
            const auto bank_byte = [&](unsigned at) {
                setup.effects.push_back({setup.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, data, at},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, (*bank)[at]});
            };
            const unsigned table = cursor->ax * 2U;
            const unsigned start = (*bank)[table] | ((*bank)[table + 1U] << 8U);
            unsigned end = start;
            while (end < bank->size() && (*bank)[end]) ++end;
            assert(end < bank->size() && end - start <= 80);
            bank_byte(table); bank_byte(table + 1U);
            for (unsigned at = start; at <= end; ++at) bank_byte(at);
            assert(memory.apply(setup).accepted);
            auto caller = prior;
            caller.next_instruction = 0x72f3; caller.next_target = 0x0666; caller.ax = cursor->ax;
            const auto text = begin_millennium_dos_colony_indexed_text(*game, *bank, memory, *cursor, caller);
            assert(text && text->start == start && text->end == end);
            assert(text->stream.helper_segment == data && text->stream.next_instruction == 0x067b);
            auto wrong = caller; ++wrong.ax;
            assert(!begin_millennium_dos_colony_indexed_text(*game, *bank, memory, *cursor, wrong));
            auto damaged = *bank; damaged[0] ^= 1U;
            assert(!begin_millennium_dos_colony_indexed_text(*game, damaged, memory, *cursor, caller));
        }
        cursor = resume_millennium_dos_colony_list(*game, memory, *cursor, 0x0666, 0x72f3);
        assert(cursor);
    }
    assert(cursor->phase == MillenniumDosColonyListPhase::complete && cursor->instruction == 0x72f8);

    // The native process admits only owned list service returns.
    prior.ax = 0x19;
    auto next = prior;
    next.next_instruction = 0x72e1; next.next_target = 0x06c3; next.ax = 0x0f;
    assert(is_millennium_dos_colony_panel_transition(prior, next));
    auto bad = next; ++bad.cx;
    assert(!is_millennium_dos_colony_panel_transition(prior, bad));
    prior = next;
    next.next_instruction = 0x72e5; next.next_target = 0x073c; next.ax = 0x0704;
    assert(is_millennium_dos_colony_panel_transition(prior, next));
    bad = next; bad.ax = 0x0804;
    assert(!is_millennium_dos_colony_panel_transition(prior, bad));
    prior = next;
    next.next_instruction = 0x72f3; next.next_target = 0x0666; next.ax = 0;
    assert(is_millennium_dos_colony_panel_transition(prior, next));
    prior = next;
    next.next_instruction = 0x72e1; next.next_target = 0x06c3; next.ax = 0x0e;
    assert(is_millennium_dos_colony_panel_transition(prior, next));
    next.next_instruction = 0x72f8; next.next_target = 0; next.ax = prior.ax;
    assert(is_millennium_dos_colony_panel_transition(prior, next));
    prior = next;
    next.next_instruction = 0x7220; next.next_target = 0x0b76; next.ax = 0x19;
    assert(is_millennium_dos_colony_panel_transition(prior, next));
}
