#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $30a2c selects writable descriptor $41724, whose first word is 4.
// $41c32 selects the 12-word, 111-row, four-plane RLE branch at
// workspace+$3ac0. Only this hash-bound source is admitted.
[[nodiscard]] inline bool draw_shuttle_descriptor_eon(NativeRuntimeMemory& memory,
    std::uint32_t previous_stop, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto workspace=read(memory,0x12fdc,4);
    if (identity.empty() || previous_stop!=0x309fa || !workspace || *workspace<0x800000U
        || *workspace>0x1000000U-0x30200U || read(memory,0x309bd,1)!=5
        || read(memory,0x309bc,1)!=1
        || !matches(memory,0x41b7c,0xb6,"19d2173a0e0a6a3d751840cf86036da7988937e28cb0f0de9b3524c76ef1f8f6")
        || !matches(memory,0x41c32,0x40,"f76fe78f37f56f027a6e532b0122dbc50ad44002ac9fc8d1d6e26922add37e29")
        || !matches(memory,0x41c70,0x1d2,"fce26231c3823b58c432658ae07ce6942ea1b88499b46efe7b5a632bdf9eb75d")
        || !matches(memory,0x412a6,6,"b16d97695a429016222079e20cf6d79ab2fea23b0670854d2587b53740dfea5d")
        || !matches(memory,0x30a16,0x1c,"ad31a5dbac74acd5b460c76bc3a8805206845d06da78d022318d3e3e87fa3e5d"))
        return false;
    const auto source=memory.read_linear_range(*workspace+0x3ac0,4275);
    if (!source || to_hex(sha256(*source))!="0f8f1a046db29a9dbd957dba0d1484424d638be93dabcec5a92c88824eec189a"
        || (*source)[0]!=0 || (*source)[1]!=0x30 || (*source)[2]!=0x80 || (*source)[3]!=0x6f) return false;
    NativeRuntimeEffectBatch batch{identity,true,{}};
    using L = NativeRuntimeAddressSpace;
    const auto add=[&](std::uint32_t at,W width,std::uint32_t value) {
        batch.effects.push_back({batch.effects.size()+1,
            {L::linear,std::nullopt,at},width,NativeRuntimeByteOrder::big_endian,value});
    };
    add(0x41724,W::word,4); add(0x41726,W::longword,2); add(0x3097a,W::word,5);
    add(0x410c8,W::word,0x30); add(0x410ca,W::word,0x806f);
    add(0x410cc,W::word,12); add(0x410ce,W::word,111);
    std::size_t cursor=4, emitted=0;
    constexpr std::size_t words=12U*111U*4U;
    const auto emit=[&](std::uint8_t a,std::uint8_t b) {
        const auto plane=emitted/(12U*111U), row=(emitted/12U)%111U, col=emitted%12U;
        const auto at=4U+plane*0x1e00U+row*64U+col*2U;
        if (at+1>=0x7800) return false;
        add(0x256c0U+static_cast<std::uint32_t>(at),W::word,(a<<8U)|b);
        ++emitted;
        return true;
    };
    while (emitted<words) {
        if (cursor>=source->size()) return false;
        const unsigned control=(*source)[cursor++], family=control>>6U;
        unsigned count=control&63U;
        if (!family) {
            count=control ? control : 65536U;
            while(count-- && emitted<words) {
                if (cursor+2>source->size() || !emit((*source)[cursor],(*source)[cursor+1])) return false;
                cursor+=2;
            }
        } else {
            std::uint8_t a,b;
            if (family==1) {
                if (cursor>=source->size()) return false;
                a=b=(*source)[cursor++];
            } else {
                if (family==2) {
                    if (cursor>=source->size()) return false;
                    count=(count<<8U)|(*source)[cursor++];
                }
                if (cursor+2>source->size()) return false;
                b=(*source)[cursor]; a=(*source)[cursor+1];
            }
            if (!count) count=65536U;
            while(count-- && emitted<words) if (!emit(a,b)) return false;
            if (family>=2 && emitted<words) cursor+=2;
        }
    }
    if (cursor!=4273) return false;
    return memory.apply(batch).accepted;
}

} // namespace eon
