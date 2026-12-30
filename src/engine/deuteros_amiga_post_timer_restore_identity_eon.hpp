#pragma once

#include "engine/deuteros_amiga_post_timer_view_restore_copy_eon.hpp"

namespace eon {

// $37f56 calls $3880a after the bootstrap copy. Its return is
// $37f5c, so the $38062 caller's continuation must not be used.
[[nodiscard]] inline DeuterosResearchDiskIdentityEon identify_deuteros_restored_view_disk(
    const DeuterosPostTimerViewRestoreCopyEon& copied, const DeuterosResearchMountedDiskEon& disk,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosResearchDiskIdentityEon out;
    if (!copied.accepted || !copied.eon_read_completed || copied.original_execution_observed
        || copied.destination != 0x12800 || copied.byte_count != 0xe00 || copied.stop_before_address != 0x37f56
        || read(memory, 0x206a0, 4) != 0x205e4 || read(memory, 0x206a4, 4) != 0x256c0
        || !matches(memory, 0x37f56, 0xc, "56412dd80dbfdeee2ce12126bfc399f960a5fc2591a6708ce33e14ae05a645e9")
        || !matches(memory, 0x3880a, 0x30, "a7eeedc94422f981a0d10ce6dba93c0e3bbb0b2cf46da1bb53373714c4d8255f")
        || !matches(memory, 0x209a2, 0x30, "cd0fc5130ffd061e7ef935147773a7e6d0f83d8a2b59c7732893f407bde643b0")
        || !matches(memory, 0x208a4, 0x1c, "4567a7d0e0aa7885550613818ce3035b4d9260334d686a25f8982f00610af83c")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(memory, 0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3")
        || !matches(memory, 0x207f0, 0x22, "f67b8ebc511a6b2916688759c5baccb008288a27c4d45d04b59c0789f7f4e687")) {
        out.error = "Restored view disk check lacks its owned caller or source";
        return out;
    }
    const auto track = disk.first_track();
    const auto signature = (std::uint32_t{track[0x3fc]} << 24U) | (std::uint32_t{track[0x3fd]} << 16U)
        | (std::uint32_t{track[0x3fe]} << 8U) | track[0x3ff];
    if (signature != (disk.data_disk() ? 0x8b632804U : 0x4452f018U)) {
        out.error = "Restored view disk signature differs";
        return out;
    }
    NativeRuntimeEffectBatch effects{"deuteros-restored-view-disk-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < 0x1600; ++i) add(0x256c0U + i, W::byte, track[i]);
    add(0x20600, W::word, 9); add(0x20602, W::byte, 0); add(0x20603, W::byte, 0);
    add(0x20608, W::longword, 0); add(0x2060c, W::longword, 0x256c0);
    add(0x20610, W::longword, 0); add(0x206a8, W::longword, signature);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.signature = signature; out.matched = disk.data_disk();
    out.stop_before_address = out.matched ? 0x37f5c : 0x3881a;
    out.eon_read_completed = out.accepted = true;
    return out;
}

} // namespace eon
