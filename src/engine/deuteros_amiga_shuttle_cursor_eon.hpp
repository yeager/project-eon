#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $3058c selects the input gate; $30514 sets the cursor rectangle and
// $411be replaces matching four-plane pixel values. This models owned
// planar memory only, without claiming hardware sprite or DMA effects.
[[nodiscard]] inline bool finish_shuttle_cursor_eon(NativeRuntimeMemory& memory,
    std::uint32_t display, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto record=read(memory,0x19d30,4);
    if(identity.empty() || !record || *record<0x1a376 || *record>=0x1a376+16*0x18
        || (*record-0x1a376)%0x18 || read(memory,*record+2,2)!=1
        || read(memory,0x309bd,1)!=5 || read(memory,0x1f168,4)!=display
        || !display || display>0x1000000U-0x7d00U
        || !matches(memory,0x30514,0x2e,"b58a7e49ff28f20f445ab36dedee5dc21d849766b981ed7498f505ead13bed6c")
        || !matches(memory,0x3058c,0x1c,"f04ea63edb4f8e2588a2d6e8775619ea9c0825b9fc7e24c290dd6bccc0b19e14")
        || !matches(memory,0x411be,0xd0,"b0ecf3726b51298d0e2806f61554fd1de4d86fcf06049e1b4f16fce033d84a5a"))
        return false;
    const auto gate=read(memory,*record+3,1);
    if(!gate) return false;
    NativeRuntimeEffectBatch batch{identity,true,{}};
    const auto add=[&](std::uint32_t at,W width,std::uint32_t value) {
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            NativeRuntimeByteOrder::big_endian,value});
    };
    add(0x222b6,W::longword,*gate==1 ? 0 : 0x21a44);
    add(0x411b6,W::longword,0x00140010);
    add(0x411ba,W::longword,0x00040003);
    // $30532 compares the record's high byte with $14. The admitted
    // record word is 1, so EXG makes source colour 14 and target 1.
    // The inner DBRA advances three bytes. The outer loop restores
    // the saved row pointer before adding the 40-byte row stride.
    for(unsigned row=0;row<4;++row) for(unsigned col=0;col<3;++col) {
        std::uint8_t planes[4]{};
        for(unsigned p=0;p<4;++p) {
            const auto v=read(memory,display+p*0x1f40U+(16U+row)*40U+20U+col,1);
            if(!v) return false;
            planes[p]=static_cast<std::uint8_t>(*v);
        }
        for(unsigned bit=0;bit<8;++bit) {
            const auto mask=static_cast<std::uint8_t>(0x80U>>bit);
            unsigned colour=0;
            for(unsigned p=0;p<4;++p) if(planes[p]&mask) colour|=1U<<p;
            if(colour!=14) continue;
            for(unsigned p=0;p<4;++p)
                planes[p]=static_cast<std::uint8_t>((planes[p]&~mask)|((1U<<p)&1U ? mask : 0));
        }
        for(unsigned p=0;p<4;++p)
            add(display+p*0x1f40U+(16U+row)*40U+20U+col,W::byte,planes[p]);
    }
    return memory.apply(batch).accepted;
}

} // namespace eon
