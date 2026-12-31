#pragma once

#include "engine/deuteros_amiga_post_timer_restore_tail_copy_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewDiskBlockEon {
    bool accepted = false, eon_read_completed = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t disk_offset = 0, destination = 0, length = 0, stop_before_address = 0;
};

// $37f9a calls $208c0 with D0=$600, D1=$12800, D7=$2c00.
// $20902 reads into $256c0, then copies the successful block to D1.
// The admitted virtual disk supplies the success path without an Exec return.
[[nodiscard]] inline DeuterosPostTimerViewDiskBlockEon read_deuteros_restored_view_disk_block(
    const DeuterosPostTimerRestoreTailCopyEon& copied, const DeuterosResearchMountedDiskEon& disk,
    NativeRuntimeMemory& memory, const DeuterosPostTimerViewRestoreEon* registered_view = nullptr) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerViewDiskBlockEon out;
    const bool registered_caller = registered_view && registered_view->accepted
        && !registered_view->restoration_required && registered_view->caller_address == 0x3803e
        && registered_view->stop_before_address == 0x38042 && copied.generation
        && registered_view->generation == copied.generation;
    const bool tail_caller = !registered_view && copied.accepted && copied.eon_copied
        && !copied.original_execution_observed && copied.generation
        && copied.source == 0x13006 && copied.destination == 0x66000 && copied.byte_count == 0x9392
        && copied.stop_before_address == 0x37f7a;
    if ((!registered_caller && !tail_caller)
        || read(memory, 0x206a0, 4) != 0x205e4 || read(memory, 0x206a4, 4) != 0x256c0
        || !matches(memory, 0x37f7a, 4, "9bc1029017a5be1211c89b3231c00b6ae0b79d964bcbbe19c17c3a63a9234930")
        || !matches(memory, 0x37f9a, 0x18, "ab8792575a991fe5c6129cfda31a8778629e09298de3a0f5570e8f59152b8c24")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(memory, 0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3")
        || !matches(memory, 0x208a4, 0x1c, "4567a7d0e0aa7885550613818ce3035b4d9260334d686a25f8982f00610af83c")
        || !matches(memory, 0x207f0, 0x22, "f67b8ebc511a6b2916688759c5baccb008288a27c4d45d04b59c0789f7f4e687")) {
        out.error = "Restored view disk block lacks its owned caller or source";
        return out;
    }
    const auto bytes = disk.range(0x2c00, 0x600);
    if (!bytes) { out.error = "Restored view disk block is unavailable"; return out; }
    NativeRuntimeEffectBatch effects{"deuteros-restored-view-disk-block-" + std::to_string(copied.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < bytes->size(); ++i) add(0x256c0U + i, W::byte, (*bytes)[i]);
    for (std::uint32_t i = 0; i < bytes->size(); ++i) add(0x12800U + i, W::byte, (*bytes)[i]);
    add(0x20600, W::word, 9); add(0x20602, W::byte, 0); add(0x20603, W::byte, 0);
    add(0x20608, W::longword, 0); add(0x2060c, W::longword, 0x256c0); add(0x20610, W::longword, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = copied.generation; out.disk_offset = 0x2c00; out.destination = 0x12800; out.length = 0x600;
    out.stop_before_address = 0x37fb2; out.eon_read_completed = out.accepted = true;
    return out;
}

} // namespace eon
