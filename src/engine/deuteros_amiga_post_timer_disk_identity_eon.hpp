#pragma once

#include "engine/deuteros_amiga_research_disk_identity_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_eon.hpp"

namespace eon {

// $38062 calls the same disk-signature service as Research. A mismatch
// reaches the original prompt at $3881a; a match returns to $38068.
[[nodiscard]] inline DeuterosResearchDiskIdentityEon advance_deuteros_post_timer_disk_identity(
    const DeuterosPostTimerEon& caller, const DeuterosResearchMountedDiskEon& mounted,
    NativeRuntimeMemory& memory, std::uint32_t caller_address = 0x38062) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosResearchDiskIdentityEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    const bool restored = caller_address == 0x38032;
    if (!caller.accepted || caller.stop_before_address != caller_address
        || (caller_address != 0x38062 && !restored) || caller.index >= 9
        || read(memory, 0x38cb8, 2) != caller.index
        || read(memory, 0x206a0, 4) != 0x205e4 || read(memory, 0x206a4, 4) != 0x256c0
        || (restored
            ? !matches(memory, 0x38032, 0xc, "56412dd80dbfdeee2ce12126bfc399f960a5fc2591a6708ce33e14ae05a645e9")
            : !matches(memory, 0x38062, 0x10, "9b1eae2fd2620c84e44c6a88821bcfa18ce5b26559aaa414a5e290e6fd09fbde"))
        || !matches(memory, 0x3880a, 0x30, "a7eeedc94422f981a0d10ce6dba93c0e3bbb0b2cf46da1bb53373714c4d8255f")
        || !matches(memory, 0x209a2, 0x30, "cd0fc5130ffd061e7ef935147773a7e6d0f83d8a2b59c7732893f407bde643b0")
        || !matches(memory, 0x208a4, 0x1c, "4567a7d0e0aa7885550613818ce3035b4d9260334d686a25f8982f00610af83c")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(memory, 0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3")
        || !matches(memory, 0x207f0, 0x22, "f67b8ebc511a6b2916688759c5baccb008288a27c4d45d04b59c0789f7f4e687"))
        return reject("Deuteros post-timer disk identity lacks its owned caller or source");
    const auto track = mounted.first_track();
    const auto signature = (std::uint32_t{track[0x3fc]} << 24U) | (std::uint32_t{track[0x3fd]} << 16U)
        | (std::uint32_t{track[0x3fe]} << 8U) | track[0x3ff];
    if (signature != (mounted.data_disk() ? 0x8b632804U : 0x4452f018U))
        return reject("Deuteros post-timer disk signature differs");
    NativeRuntimeEffectBatch effects{"deuteros-post-timer-disk-identity-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < track.size(); ++i) add(0x256c0U + i, W::byte, track[i]);
    add(0x20600, W::word, 9); add(0x20602, W::byte, 0); add(0x20603, W::byte, 0);
    add(0x20608, W::longword, 0); add(0x2060c, W::longword, 0x256c0);
    add(0x20610, W::longword, 0); add(0x206a8, W::longword, signature);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    out.signature = signature; out.matched = signature == 0x8b632804U;
    out.stop_before_address = out.matched ? (restored ? 0x38038 : 0x38068) : 0x3881a;
    out.eon_read_completed = out.accepted = true;
    return out;
}

} // namespace eon
