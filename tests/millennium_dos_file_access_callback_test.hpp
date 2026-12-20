#pragma once

#include "engine/millennium_dos_file_access_callback.hpp"
#include "engine/millennium_dos_file_access_dispatch.hpp"
#include "engine/millennium_dos_file_panel_slot_request.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_file_access_callback(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"file-access-callback-fixture", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, size] : {std::pair{0x321fU, 0x40U}, {0x7511U, 0x10U},
            {0x76cfU, 0x21U}, {0xc958U, 0x1cU}, {0xc6d5U, 0x15U},
            {0xc7e5U, 0x15U}, {0xc60cU, 0x34U}, {0x0bd7U, 8U}})
        for (unsigned i = 0; i < size; ++i) put(start + i, game[start + i - 0x100U]);
    put(0x75a6, 0x1f); put(0x75a7, 0x32); put(0x75a8, 8);
    put(0x75ac, 0); put(0x75ad, 0); put(0x75ae, 0);
    put(0x75a9, 0xf3); put(0xda13, 1); put(0x75aa, 0x19); put(0x75ab, 0x75);
    put(0x6e92, 0); put(0xc640, 0); put(0xc641, 0);
    put(0x07d8, 0);
    assert(memory.apply(seed).accepted);
    const auto write_byte = [&](unsigned at, std::uint8_t value) {
        NativeRuntimeEffectBatch batch{"file-access-fixture-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
              MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value}}};
        assert(memory.apply(batch).accepted);
    };
    const auto initial = memory.checksum();
    assert(!enter_millennium_dos_file_access_callback(memory, 0x3000, game, false));
    assert(memory.checksum() == initial);
    for (unsigned index = 0; index < 8; ++index) {
        const bool load = index < 4;
        write_byte(0x75a9, static_cast<std::uint8_t>(0xf3U + index));
        write_byte(0xda13, static_cast<std::uint8_t>(index % 4U + 1U));
        write_byte(0x75aa, load ? 0x19 : 0x11);
        const auto callback = enter_millennium_dos_file_access_callback(memory, 0x3000, game, true);
        assert(callback && callback->load == load && callback->slot == index % 4U + 1U
            && callback->next_instruction == 0xc958);
        assert(memory.read_dos_owned_byte(0x3000, 0x6e92) == (load ? 1 : 0));
        const auto request = dispatch_millennium_dos_file_access_slot(memory, 0x3000, game, true);
        assert(request && request->slot == callback->slot
            && request->filename_offset == 0xc60cU + (index % 4U) * 13U
            && request->dos_wrapper == (load ? 0x53a : 0x557));
        MillenniumDosPostGxSequenceCheckpoint prior{};
        prior.generation = 1; prior.game_segment = 0x3000; prior.eon_owned = true;
        prior.next_instruction = 0x76e8; prior.next_target = prior.cx = load ? 0x7519 : 0x7511;
        auto wrong = prior; wrong.next_target = load ? 0x7511 : 0x7519; wrong.cx = wrong.next_target;
        const auto before = memory.checksum();
        assert(!begin_millennium_dos_file_panel_slot(game, memory, wrong));
        assert(memory.checksum() == before);
        const auto cursor = begin_millennium_dos_file_panel_slot(game, memory, prior);
        assert(cursor && cursor->instruction == 0xc958 && cursor->target == 0x0bd7
            && cursor->slot == callback->slot && cursor->load == load);
        auto bad_cursor = *cursor; bad_cursor.slot = 0;
        const auto before_resume = memory.checksum();
        assert(!resume_millennium_dos_file_panel_slot(game, memory, bad_cursor));
        assert(memory.checksum() == before_resume);
        const auto pending = resume_millennium_dos_file_panel_slot(game, memory, *cursor);
        assert(pending && pending->slot == request->slot && pending->operation == request->operation
            && pending->filename_offset == request->filename_offset
            && pending->dos_wrapper == request->dos_wrapper);
    }
    write_byte(0xda13, 0);
    const auto invalid = memory.checksum();
    assert(!enter_millennium_dos_file_access_callback(memory, 0x3000, game, true));
    assert(memory.checksum() == invalid);
}
} // namespace eon::test
