#pragma once

#include "engine/millennium_dos_file_panel_reference_slots.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_reference_slots(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> original_save) {
    MillenniumDosSaveSession save(original_save);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-reference-slots-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xc9b5U, 0x38U}, {0x053aU, 0x20U},
             {0x0574U, 0x22U}, {0x0596U, 0x14U}, {0xc60cU, 0x34U}, {0x7511U, 0x10U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (unsigned at = 0xc56c; at < 0xc56c + 26U; ++at) put(at, 0);
    for (unsigned at = 0xc642; at < 0xc652; ++at) put(at, 0xff);
    put(0xda00, 0); put(0xda01, 0);
    assert(memory.apply(seed).accepted);
    assert(read_millennium_dos_original_first_slot_header(save, memory, cs, game,
        {0xc9bb, 0x053a, 0xc60c, 4, 1}, 5));
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true; prior.cx = 0x7415;
    prior.next_instruction = 0xc9d5; prior.si = 0xc582; prior.dx = 0xc56c; prior.remaining = 4;
    for (const std::uint16_t cx : {0x7511, 0x7519}) {
        auto slot_memory = memory;
        NativeRuntimeEffectBatch state{"file-panel-slot-caller-" + std::to_string(cx), true, {}};
        for (const auto& [at, width, value] : {
            std::tuple{0x75aaU, MemoryTransferElementWidth::word, cx},
            {0x6e92U, MemoryTransferElementWidth::byte, static_cast<std::uint16_t>(cx == 0x7519)}})
            state.effects.push_back({state.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        assert(slot_memory.apply(state).accepted);
        auto slot_prior = prior;
        slot_prior.cx = cx;
        const auto next = resume_millennium_dos_file_panel_forward_eon(save, slot_memory, game, slot_prior);
        assert(next);
        slot_prior.next_instruction = next->next.instruction;
        slot_prior.next_target = next->next.target;
        slot_prior.si = slot_prior.dx = next->next.dx;
        slot_prior.remaining = 3; slot_prior.ax = next->ax;
        assert(scan_millennium_dos_reference_remaining_slots(save, slot_memory, game, slot_prior));
        slot_prior.cx = cx == 0x7511 ? 0x7519 : 0x7511;
        assert(!scan_millennium_dos_reference_remaining_slots(save, slot_memory, game, slot_prior));
    }
    const auto first = resume_millennium_dos_file_panel_forward_eon(save, memory, game, prior);
    assert(first);
    prior.next_instruction = first->next.instruction; prior.next_target = first->next.target;
    prior.si = prior.dx = first->next.dx; prior.remaining = 3; prior.ax = first->ax;
    const auto checksum = memory.checksum();
    auto invalid = prior; invalid.remaining = 2;
    assert(!scan_millennium_dos_reference_remaining_slots(save, memory, game, invalid));
    assert(memory.checksum() == checksum);
    const auto result = scan_millennium_dos_reference_remaining_slots(save, memory, game, prior);
    assert(result && result->policy == MillenniumDosFilePanelSlotPolicy::eon_reference_release_only
        && result->instruction == 0xc9e8 && result->si == 0xc640 && result->di == 0xc652);
    for (unsigned i = 0; i < 4; ++i)
        assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc642U + i)) == original_save[0x16U + i]);
    for (unsigned slot = 1; slot < 4; ++slot) for (unsigned i = 0; i < 4; ++i)
        assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc642U + slot * 4U + i)) == (i == 2 ? 2 : 0));
    assert(memory.read_dos_owned_byte(cs, 0xda00) == 2);
}
} // namespace eon::test
