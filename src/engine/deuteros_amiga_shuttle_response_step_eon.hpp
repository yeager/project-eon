#pragma once

#include "engine/deuteros_amiga_shuttle_display_input_gate_eon.hpp"

namespace eon {

struct DeuterosShuttleResponseStepEon {
    std::uint32_t stop_before=0;
    std::uint8_t response=0;
    std::optional<std::uint16_t> color00;
};

// $40638 calls the queue helper. A $43 response toggles the
// current word and reaches the repeated call at $40662.
[[nodiscard]] inline std::optional<DeuterosShuttleResponseStepEon>
advance_deuteros_shuttle_response_step_eon(std::uint32_t entry, NativeRuntimeMemory& memory,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W=MemoryTransferElementWidth;
    if (entry!=0x40638 || identity.empty()
        || !matches(memory,0x40638,0x3c,"b47192ea229873ef1ae47f841d044393bfd3e7e1a7fc0ca92308a555c2eb84d0")
        || !matches(memory,0x1f238,0x22,"9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0"))
        return std::nullopt;
    const auto pending=read(memory,0x1eed6,2);
    if (!pending) return std::nullopt;
    DeuterosShuttleResponseStepEon result{0x40574,0,std::nullopt};
    if (!*pending) return result;
    const auto queue=memory.read_linear_range(0x1eec0,21);
    if (!queue) return std::nullopt;
    result.response=(*queue)[0];
    std::optional<std::uint32_t> state;
    if (result.response==0x43) {
        state=read(memory,0x1bf36,2);
        if (!state) return std::nullopt;
        result.stop_before=0x40662;
        result.color00=(*state ^ 0x0101U) ? 0x0f00 : 0x00f0;
    }
    NativeRuntimeEffectBatch batch{identity,true,{}};
    const auto add=[&](std::uint32_t at,W width,std::uint32_t value) {
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            NativeRuntimeByteOrder::big_endian,value});
    };
    for(unsigned i=0;i<20;++i) add(0x1eec0+i,W::byte,(*queue)[i+1]);
    add(0x1eed6,W::word,*pending-1U);
    if (state) add(0x1bf36,W::word,*state ^ 0x0101U);
    if (!memory.apply(batch).accepted) return std::nullopt;
    return result;
}

// $40662 preserves D1 across the queue call. One invocation follows
// one return only, including the empty-queue backedge.
[[nodiscard]] inline std::optional<DeuterosShuttleResponseStepEon>
advance_deuteros_shuttle_repeated_response_step_eon(const DeuterosShuttleResponseStepEon& previous,
    NativeRuntimeMemory& memory, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W=MemoryTransferElementWidth;
    if (identity.empty() || previous.stop_before!=0x40662 || !previous.color00
        || (*previous.color00!=0x0f00 && *previous.color00!=0x00f0)
        || !matches(memory,0x40638,0x3c,"b47192ea229873ef1ae47f841d044393bfd3e7e1a7fc0ca92308a555c2eb84d0")
        || !matches(memory,0x1f238,0x22,"9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0"))
        return std::nullopt;
    const auto pending=read(memory,0x1eed6,2);
    if (!pending) return std::nullopt;
    DeuterosShuttleResponseStepEon result{0x40662,0,previous.color00};
    if (!*pending) return result;
    const auto queue=memory.read_linear_range(0x1eec0,21);
    if (!queue) return std::nullopt;
    result.response=(*queue)[0];
    if (result.response==0x43) result.stop_before=0x40574;
    NativeRuntimeEffectBatch batch{identity,true,{}};
    for(unsigned i=0;i<20;++i)
        batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1eec0U+i},
            W::byte,NativeRuntimeByteOrder::big_endian,(*queue)[i+1]});
    batch.effects.push_back({21,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1eed6},
        W::word,NativeRuntimeByteOrder::big_endian,*pending-1U});
    if (!memory.apply(batch).accepted) return std::nullopt;
    return result;
}

} // namespace eon
