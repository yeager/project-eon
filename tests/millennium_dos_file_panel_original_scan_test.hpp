#pragma once

#include "engine/millennium_dos_file_panel_forward_policy.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_panel_original_scan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> original_save) {
    MillenniumDosSaveSession save(original_save);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-panel-original-scan-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xc9b5U, 0x38U}, {0x053aU, 0x20U},
             {0x0574U, 0x22U}, {0x0596U, 0x14U}, {0xc60cU, 13U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < 26; ++i) put(0xc56cU + i, 0);
    for (unsigned i = 0; i < 4; ++i) put(0xc642U + i, 0);
    put(0xda00, 0); put(0xda01, 0);
    assert(memory.apply(seed).accepted);
    const MillenniumDosFilePanelScanRequest request{0xc9bb, 0x053a, 0xc60c, 4, 1};
    const auto checksum = memory.checksum();
    assert(!scan_millennium_dos_original_first_slot(save, memory, cs, game, request, 5, false));
    assert(memory.checksum() == checksum);
    auto split = memory;
    const auto read = read_millennium_dos_original_first_slot_header(save, split, cs, game, request, 5);
    assert(read && read->instruction == 0xc9d5 && read->si == 0xc582);
    assert(split.read_dos_owned_byte(cs, 0xc642) == 0);
    const auto read_checksum = split.checksum();
    auto policy_memory = split;
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.map_navigation = true;
    prior.cx = 0x7415; prior.next_instruction = 0xc9d5;
    prior.si = 0xc582; prior.dx = 0xc56c; prior.remaining = 4;
    auto detached = prior;
    detached.eon_owned = false;
    assert(!resume_millennium_dos_file_panel_forward_eon(save, policy_memory, game, detached));
    assert(policy_memory.checksum() == read_checksum);
    detached = prior; detached.si = 0xc580;
    assert(!resume_millennium_dos_file_panel_forward_eon(save, policy_memory, game, detached));
    assert(policy_memory.checksum() == read_checksum);
    const auto policy = resume_millennium_dos_file_panel_forward_eon(save, policy_memory, game, prior);
    assert(policy && policy->policy == MillenniumDosFilePanelStringPolicy::eon_forward_table
        && policy->next.slot == 2 && policy->next.dx == 0xc619 && policy->next.cx == 3);
    assert(policy->ax == static_cast<std::uint16_t>(original_save[0x18] | (original_save[0x19] << 8U)));
    assert(!resume_millennium_dos_original_first_slot_header(split, cs, *read, false));
    assert(split.checksum() == read_checksum);
    const auto resumed = resume_millennium_dos_original_first_slot_header(split, cs, *read, true);
    assert(resumed && resumed->slot == 2);
    const auto next = scan_millennium_dos_original_first_slot(save, memory, cs, game, request, 5, true);
    assert(next && next->slot == 2 && next->dx == 0xc619 && next->cx == 3);
    assert(memory.read_dos_owned_byte(cs, 0xda00) == 5);
    for (unsigned i = 0; i < 26; ++i)
        assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc56cU + i)) == original_save[i]);
    for (unsigned i = 0; i < 4; ++i)
        assert(memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0xc642U + i)) == original_save[0x16U + i]);
    const auto after = memory.checksum();
    assert(split.checksum() == after);
    assert(policy_memory.checksum() == after);
    assert(!scan_millennium_dos_original_first_slot(save, memory, cs, game, *next, 6, true));
    assert(memory.checksum() == after);
}
} // namespace eon::test
