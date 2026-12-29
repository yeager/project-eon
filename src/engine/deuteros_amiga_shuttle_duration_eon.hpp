#pragma once

#include "engine/deuteros_amiga_shuttle_eta_eon.hpp"

namespace eon {

// $3083a admits kind one. $316f8 formats the record duration and the
// live aggregate. The zero-duration coordinate helper is bounded to (0,0).
[[nodiscard]] inline bool advance_deuteros_shuttle_duration_eon(NativeRuntimeMemory& memory,
    std::uint32_t record, const DeuterosShuttleFuelEon& fuel, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto display=read(memory,0x1f168,4), duration=read(memory,record+8,2);
    const auto aggregate=read(memory,0x1378e,4);
    if (identity.empty() || fuel.stop_before!=0x3083a || !display || !duration || !aggregate
        || record<0x1a376 || record>=0x1a376+16*0x18 || (record-0x1a376)%0x18
        || read(memory,0x19d30,4)!=record || read(memory,record,2)!=0 || read(memory,record+2,2)!=1
        || read(memory,record+7,1)!=0 || *display<0x70000U || *display>0x1000000U-0x7d00U
        || fuel.eta_position!=*display+22U*160U+16U || read(memory,0x1f974,4)!=*display+24U*160U+16U
        || read(memory,0x1f96c,4)!=0x1f904 || read(memory,0x1f970,4)!=0x1f8ec
        || read(memory,0x1f98c,1)!=1 || read(memory,0x1f98e,1)!=1 || read(memory,0x1fe54,1)!=0)
        return false;
    if (!matches(memory,0x3083a,0x38,"66e761d8e8497d5ebdb2a7e5650921b3aaa4aa7ca1f8ef9c828fc34d71e4c7be")
        || !matches(memory,0x316f8,0x8e,"7341cd0e1d2352e6fdecee9112d693bd68c93682fdcd185268c02569386cdb03")
        || !matches(memory,0x1fe6c,0x70,"66ab5ef3910b15991dadb5b1404019e8eb874e21e78ec2ced3ac070776310861")
        || !matches(memory,0x1f9a4,0xa,"47c80d7f0b7e2c4c53f91535f4ce6e090af48b681db25bfc9209676ce78bceed")
        || !matches(memory,0x1fc22,0xe8,"462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory,0x1f46e,0x2f8,"78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return false;
    if (!*duration && (read(memory,record+10,1)!=0 || read(memory,record+12,1)!=0
        || !matches(memory,0x3518e,0x12,"7dc2a8926ef4f923386c72cfab0e892c4a3955c93f56251204e5af28adb6561a")
        || !matches(memory,0x351ae,0x1a,"8960743c229c97108c42006776b60a7cff2708725b53dd778efa1173e08acbbd")
        || !matches(memory,0x351f6,0x46,"7090aa868a7abdfc470c363bdc9feba95e3d6f4644a720ee0e008976685412db")
        || !matches(memory,0x352b0,0x60,"deb00769880bb3cfc103b32533708cc2dae664d61489e0e7493c7065b4a28994")
        || !matches(memory,0x1c3b8,0x30,"d16a7ed521f2fb026a1a1af6311c292c731e55594390758835bd536696ed14a5")))
        return false;
    // Restrict to the decimal range for which the source's word divisions
    // and four-digit prefix have the verified ordinary representation.
    const auto sum=std::uint64_t{*aggregate}+std::uint64_t{*duration}*100U;
    if (sum>=655360000ULL) return false; // DIVU.W $2710 must fit its quotient.
    const auto total=static_cast<std::uint32_t>(sum);
    const auto high=total/100000U, mid=(total/100U)%1000U, low=total%100U;
    const std::array<unsigned,11> chars{
        '0'+high/1000U,'0'+high/100U%10U,'0'+high/10U%10U,'0'+high%10U,' ',
        '0'+mid/100U,'0'+mid/10U%10U,'0'+mid%10U,'.','0'+low/10U,'0'+low%10U};
    const auto font=memory.read_linear_range(0x1f46e,0x2f8), fg=memory.read_linear_range(0x1f904,8);
    if (!font || !fg) return false;
    NativeRuntimeEffectBatch batch{identity,true,{}};
    const auto add=[&](std::uint32_t at,W width,std::uint32_t value) {
        batch.effects.push_back({batch.effects.size()+1U,{NativeRuntimeAddressSpace::linear,std::nullopt,at},
            width,NativeRuntimeByteOrder::big_endian,value});
    };
    for(unsigned x=0;x<chars.size();++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
        const auto at=*display+24U*160U+16U+x+y*40U+p*0x1f40U;
        const auto old=read(memory,at,1);
        if (!old) return false;
        const auto bits=(*font)[(chars[x]-0x20U)*8U+y];
        add(at,W::byte,(*old & static_cast<std::uint8_t>(~bits)) | ((*fg)[2U*p+1U]&bits));
    }
    if (!*duration) {
        // $3518e calls $352b0 twice for the admitted zero coordinates.
        for(unsigned i=0;i<5;++i) add(0x354c6U+2U*i,W::word,i==3 ? 2 : 0);
    }
    add(0x1f974,W::longword,*display+24U*160U+27U);
    add(0x1fe54,W::byte,0);
    add(0x1f98e,W::byte,0);
    add(0x1f98c,W::byte,0);
    return memory.apply(batch).accepted;
}

} // namespace eon
