#pragma once

#include "engine/deuteros_amiga_earth_shuttle_action_eon.hpp"

#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_earth_shuttle_action(std::span<const std::uint8_t> stage) {
    using namespace eon;
    assert(stage.size() == 0x6ca00);
    DeuterosAmigaTitleActionDispatchProfile profile;
    profile.coordinate_selector_sha256 = DeuterosAmigaTitleHitSelectionEonCompatibilityService::selector_sha256;
    profile.upper_hit_map_sha256 = "cf578644be98bd6cbbd3e3f3da8053d393b7d3cd111fb9ff02a320aa10821c78";
    profile.lower_hit_map_sha256 = "4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562";
    profile.caller_sha256 = "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c";
    profile.dispatch_table_sha256 = "f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e";
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-earth-shuttle-stage", true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&](std::uint32_t a, W w, std::uint32_t v) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, a}, w, NativeRuntimeByteOrder::big_endian, v});
    };
    for (const auto& [a,n] : std::array<std::pair<unsigned,unsigned>, 16>{{
        {0x216ec,38},{0x21850,74},{0x21408,4},{0x22354,60},{0x3f780,38},{0x2021e,66},
        {0x3f92e,14},{0x332f4,0x68},{0x39982,0x52},{0x366e8,0x1e},{0x36730,0x5a},
        {0x3349e,0x48},{0x336cc,0xe},{0x3fbf8,0xb8},{0x3f8f6,14},{0x3f7fa,14}}}) {
        for(unsigned i=0;i<n;++i) add(a+i,W::byte,stage[a+i-0x13000]);
    }
    add(0x1ffc8,W::word,176); add(0x1ffce,W::word,22);
    add(0x22292,W::longword,0); add(0x222b2,W::longword,0x216ec);
    add(0x222b6,W::longword,0x21850); add(0x3f77e,W::word,3);
    add(0x222be,W::byte,0); add(0x3f752,W::byte,0); add(0x1c396,W::byte,0);
    add(0x1ffd8,W::byte,0); add(0x1ffd9,W::byte,0); add(0x3f7be,W::word,0);
    add(0x19d30,W::longword,0x1a376); add(0x1a379,W::byte,1);
    add(0x1a37c,W::byte,0); add(0x1a37d,W::byte,0);
    add(0x1a386,W::word,0); add(0x1c374,W::word,0);
    add(0x20284,W::longword,0);
    assert(memory.apply(batch).accepted);
    DeuterosAmigaTitleHitSelectionEonCompatibilityService svc(1);
    const auto hit = svc.advance(1,0x223f0,profile,stage,0x13000,memory);
    assert(hit.accepted && hit.outcome);
    const auto dispatch = svc.advance_pre_dispatch(1,*hit.outcome,profile,stage,0x13000,memory);
    assert(dispatch.accepted && dispatch.outcome);
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    button.generation=1; button.host_event_count=2; button.stop_before_address=0x22354;
    button.pointer_x=176; button.pointer_y=22; button.input_word=1; button.eon_applied=true;
    auto invalid = memory;
    assert(invalid.apply({"test-earth-shuttle-unknown-cargo", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1a386},
        W::word, NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    assert(!advance_deuteros_amiga_earth_shuttle_action(button,*hit.outcome,*dispatch.outcome,invalid).accepted);
    const auto action = advance_deuteros_amiga_earth_shuttle_action(button,*hit.outcome,*dispatch.outcome,memory);
    assert(action.accepted && action.stop_before_address == 0x33386);
    assert(deuteros_action_button_detail::read(memory,0x3f7be,2)==12);
    assert(memory.read_linear_range(0x3f7de,14)==memory.read_linear_range(0x3f7fa,14));
}
} // namespace eon::test
