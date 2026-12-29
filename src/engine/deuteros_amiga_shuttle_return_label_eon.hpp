#pragma once

#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"

namespace eon {

// The mode-two return emits indexed streams 2 and $13 after the planet.
// Stream 2 is a space. Stream $13 is the resident Shuttle label.
[[nodiscard]] inline std::optional<DeuterosShuttlePlanetTextEon>
advance_shuttle_return_label_eon(NativeRuntimeMemory& memory, std::uint32_t display,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || !display || display > 0x1000000U-0x7d00U
        || read(memory,0x1f168,4)!=display || read(memory,0x1f97c,4)!=0x1c482
        || read(memory,0x1f98c,1)!=0 || read(memory,0x1f98e,1)!=0
        || read(memory,0x1f99c,4)!=0x1f46e || read(memory,0x1f9a0,4)!=1
        || read(memory,0x1f96c,4)!=0x1f964 || read(memory,0x1f970,4)!=0x1f8ec
        || read(memory,0x1c482U+2U*2U,2)!=0x1c7d1U-0x1c482U
        || read(memory,0x1c482U+0x13U*2U,2)!=0x1c888U-0x1c482U
        || !matches(memory,0x1c7d1,2,"869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")
        || !matches(memory,0x1c888,9,"083e46626cbb558c770912def5157700f23267737243254bd64999444bf68bcf")
        || !matches(memory,0x1fb9a,0x18,"173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory,0x1fa00,0x40,"d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory,0x1fc22,0xe8,"462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory,0x20af4,0x2c,"1a2da27c14f3c4d9a5dca53aebd029a6e0980db1b09ab284f457afa8c4c67bb7"))
        return std::nullopt;
    const auto cursor=read(memory,0x1f974,4);
    const auto bg=memory.read_linear_range(0x1f8ec,8), fg=memory.read_linear_range(0x1f964,8);
    const auto text=memory.read_linear_range(0x1c888,8);
    if (!cursor || *cursor<display || !bg || !fg || !text) return std::nullopt;
    const auto offset=*cursor-display;
    if (offset>=0x1f40U || offset%40U+9U>40U || offset/40U+8U>200U) return std::nullopt;
    NativeRuntimeEffectBatch effects{identity,true,{}};
    for (unsigned col=0;col<9;++col) {
        const auto ch=col ? (*text)[col-1U] : static_cast<std::uint8_t>(' ');
        if (ch<0x20 || ch>0x7e) return std::nullopt;
        const auto font=memory.read_linear_range(0x1f46eU+(ch-0x20U)*8U,8);
        if (!font) return std::nullopt;
        for (unsigned row=0;row<8;++row) for (unsigned plane=0;plane<4;++plane) {
            const auto at=*cursor+col+row*40U+plane*0x1f40U;
            if (!memory.read_linear_range(at,1)) return std::nullopt;
            const auto bits=(*font)[row];
            const auto pixel=static_cast<std::uint8_t>(((*bg)[plane*2U+1U]&~bits)
                | ((*fg)[plane*2U+1U]&bits));
            effects.effects.push_back({effects.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,at},W::byte,
                NativeRuntimeByteOrder::big_endian,pixel});
        }
    }
    effects.effects.push_back({effects.effects.size()+1,
        {NativeRuntimeAddressSpace::linear,std::nullopt,0x1f974},W::longword,
        NativeRuntimeByteOrder::big_endian,*cursor+9U});
    if (!memory.apply(effects).accepted) return std::nullopt;
    return DeuterosShuttlePlanetTextEon{0x223e4,0x13,0x77888,
        "deuteros.amiga.shuttle-view.shuttle",8,*cursor+1U,8};
}

} // namespace eon
