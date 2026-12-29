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

// The $30542 tail jump to the cursor leaves $302fe on the stack.
// For the new shuttle, $3036e returns immediately on its gate byte.
// $30304 then returns to the Earth City action caller at $223de.
[[nodiscard]] inline bool finish_shuttle_callback_return_eon(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto record=read(memory,0x19d30,4);
    return record && *record>=0x1a376 && *record<0x1a376+16*0x18
        && (*record-0x1a376)%0x18==0 && read(memory,*record+3,1)==1
        && read(memory,0x222b6,4)==0
        && matches(memory,0x223dc,2,"6394179f6a118c5882b3d75c31a9fe011a2e8fd637e95802e25d3d782704e068")
        && matches(memory,0x301fc,0x1c,"d83c97b792b472ca94994c2fbc524dbd37299f4352980acf989a7f6f0fc5cd0d")
        && matches(memory,0x302b8,0x40,"1a1883330190bb714aeb05c3b9b56099248a464b3d88bb084a90b741ce3e9a21")
        && matches(memory,0x302fe,8,"74d18a767cf9d46c1918bc38cef9866a2b46e896e55e4a91548cee0bafa6e385")
        && matches(memory,0x3036e,0x10,"a814411398c3450e58faf3d0f430970c3bc086c7849a872c584356bff519d323");
}

struct DeuterosShuttleModeReturnEon {
    bool accepted=false, cache_updated=false;
    std::uint32_t stop_before=0, value=0, detail=0;
};

// $223de calls the mode dispatcher. Mode two selects $20b60,
// which supplies the high-bit value and the fixed detail $13.
[[nodiscard]] inline DeuterosShuttleModeReturnEon advance_shuttle_mode_return_eon(
    NativeRuntimeMemory& memory, std::uint64_t generation, std::uint64_t event_count) {
    using namespace deuteros_action_button_detail;
    DeuterosShuttleModeReturnEon out;
    if (!generation || !event_count || read(memory,0x1be86,1)!=2 || read(memory,0x222be,1)!=0
        || !matches(memory,0x223de,0x12,"1ce1a9b34b365e64b85f9dc961c634d9ddbd1525c6dc56f46ef080115117ee4a")
        || !matches(memory,0x20aa6,0x16,"7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory,0x20abc,0x64,"5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory,0x20b20,0x40,"ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")
        || !matches(memory,0x20b60,0x10,"c021e72f17a634da0a19e07aa95990b3baae22dbe5155ab2a32fcc6359651dd0"))
        return out;
    const auto value=read(memory,0x19d48,1), cached=read(memory,0x1be88,4), detail=read(memory,0x1be8c,4);
    if (!value || !cached || !detail) return out;
    const auto next=0x80000000U|*value;
    out.value=next;
    out.detail=0x13;
    out.cache_updated=*cached!=next || *detail!=0x13;
    if (out.cache_updated) {
        const auto applied=memory.apply({"deuteros-shuttle-mode-return-"+std::to_string(generation)
            +"-"+std::to_string(event_count),true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1be88},MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian,next},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1be8c},MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian,0x13}}});
        if (!applied.accepted) return {};
    }
    out.stop_before=out.cache_updated ? 0x1fb9a : 0x223e4;
    out.accepted=true;
    return out;
}

} // namespace eon
