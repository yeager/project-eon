#pragma once

#include "engine/deuteros_amiga_shuttle_input_return_eon.hpp"

namespace eon {

// Continue the clear-service path after $4057a. Leave graphics, pause,
// timer expiry and queued responses at their actual service boundaries.
[[nodiscard]] inline DeuterosShuttleInputReturnEon advance_shuttle_outer_loop_eon(
    const DeuterosShuttleInputReturnEon& previous, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!previous.accepted || !previous.generation || !previous.event_count
        || previous.stop_before!=0x4057a || previous.waiting_for_release || previous.graphics_pending
        || !matches(memory,0x4057a,6,"48d0a637aaa17ddf862d546ff8a31c28686b96322b55e7287edba6525bb5bcf0")
        || !matches(memory,0x23e4e,0xe,"3a2a425355d3646950f226a7e75ba5be922d3912f0a0503c9ff20bad089af4c1")
        || !matches(memory,0x22bb4,22,"ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9")
        || !matches(memory,0x40580,0x50,"30d6e88c20d6d8c2b47a52bec6ecc7b1cfa45fb90b99e7d02648c8c642742a61"))
        return {};
    const auto pause=read(memory,0x20291,1), graphics=read(memory,0x20290,1);
    if (!pause || !graphics) return {};
    auto out=previous;
    if (*pause) { out.stop_before=0x22bbc; return out; }
    if (*graphics) { out.stop_before=0x23e60; return out; }
    const auto x=read(memory,0x1ffc8,2), old_x=read(memory,0x40414,2);
    const auto timer=read(memory,0x40410,4), display=read(memory,0x1bf36,1);
    if (!x || !old_x || !timer || !display) return {};
    const bool reset=*x!=*old_x;
    if (!reset && *timer>=0xea60U) {
        const auto inhibit=read(memory,0x22d34,2);
        if (!inhibit) return {};
        if (*inhibit!=0x11U) { out.stop_before=0x405b6; return out; }
    }
    if (reset) {
        const auto applied=memory.apply({"deuteros-shuttle-outer-loop-"
            +std::to_string(previous.generation)+"-"+std::to_string(previous.event_count),true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x40414},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian,*x},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x40410},MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian,0}}});
        if (!applied.accepted) return {};
    }
    out.stop_before=*display ? 0x405d0U : 0x40638U;
    if (!*display) {
        const auto pending=read(memory,0x1eed6,2);
        if (!pending || !matches(memory,0x40638,6,"88e2b3531aa5cb582d1ed1a672f9a524c89cbdf572c7a7d77c8cc7f4e6db695d")
            || !matches(memory,0x1f238,0x22,"9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0")
            || !matches(memory,0x4063e,4,"bf0171baee0f81083b9f6115600dfc7cc54cfc2ffd13d770b217289f7d2d2236")
            || !matches(memory,0x40670,4,"946d17008ce7695dd09395a09a29cc1134317a6bdbb5a44798c6756d63a616d3"))
            return {};
        if (!*pending) out.stop_before=0x40574;
    }
    return out;
}

} // namespace eon
