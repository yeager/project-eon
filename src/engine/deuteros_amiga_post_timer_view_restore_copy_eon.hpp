#pragma once

#include "engine/deuteros_amiga_post_timer_view_restore_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewRestoreCopyEon {
    bool accepted = false, eon_read_completed = false, original_execution_observed = false;
    std::string error;
    std::uint32_t destination = 0, byte_count = 0, stop_before_address = 0;
};

// $37f0a reads the first track into the scratch buffer and copies
// 896 longwords to the bootstrap destination. Stop before $3880a.
[[nodiscard]] inline DeuterosPostTimerViewRestoreCopyEon restore_deuteros_post_timer_view_copy(
    const DeuterosPostTimerViewRestoreEon& branch, const DeuterosResearchMountedDiskEon& disk,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerViewRestoreCopyEon out;
    if (!branch.accepted || !branch.restoration_required || branch.display_base != 0x8ab00
        || branch.stop_before_address != 0x37f0a || read(memory, 0x12ff4, 4) != branch.display_base
        || read(memory, 0x206a0, 4) != 0x205e4 || read(memory, 0x206a4, 4) != 0x256c0
        || !matches(memory, 0x37f0a, 0x4c, "a97c4943c990e6c50de3ba32407632ff085693719a24cfea167512de80000c56")
        || !matches(memory, 0x207cc, 0x24, "36263e5d0c5d296ca8d59fd059f6430542d651c6f67b51f0436660ede9f9b128")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")) {
        out.error = "Post-timer view copy lacks its owned branch, disk request or source";
        return out;
    }
    const auto track = disk.first_track();
    NativeRuntimeEffectBatch effects{"deuteros-post-timer-view-copy-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < 0x1600; ++i) add(0x256c0U + i, W::byte, track[i]);
    for (std::uint32_t i = 0; i < 0xe00; ++i) add(0x12800U + i, W::byte, track[i]);
    add(0x20600, W::word, 9); add(0x20602, W::byte, 0); add(0x20603, W::byte, 0);
    add(0x20608, W::longword, 0); add(0x2060c, W::longword, 0x256c0);
    add(0x20610, W::longword, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.destination = 0x12800; out.byte_count = 0xe00; out.stop_before_address = 0x37f56;
    out.eon_read_completed = out.accepted = true;
    return out;
}

} // namespace eon
