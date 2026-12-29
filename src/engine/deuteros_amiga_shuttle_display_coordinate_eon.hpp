#pragma once

#include "engine/deuteros_amiga_shuttle_display_number_eon.hpp"

namespace eon {

struct DeuterosShuttleDisplayCoordinateEon {
    std::uint32_t cursor_after=0, stop_before=0;
    std::array<std::uint8_t,4> glyphs{};
};

// $405ea passes the word at $1ffc8 to $1fe6c. Its thousands,
// hundreds and tens pass through $1fea8 before the units digit.
[[nodiscard]] inline std::optional<DeuterosShuttleDisplayCoordinateEon>
advance_deuteros_shuttle_display_coordinate_eon(const DeuterosShuttleDisplayNumberEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W=MemoryTransferElementWidth;
    const auto value=read(memory,0x1ffc8,2);
    if (identity.empty() || !graphics.generation || graphics.display_byte_count!=0x7d00
        || previous.stop_before!=0x405ea || (previous.count!=1 && previous.count!=2)
        || previous.cursor_after!=graphics.display_base+0x29aU+previous.count
        || !value || *value>9999 || read(memory,0x1f168,4)!=graphics.display_base
        || read(memory,0x1f974,4)!=previous.cursor_after || read(memory,0x1fe54,1)!=0
        || read(memory,0x1f98c,1)!=0 || read(memory,0x1f98e,1)!=0
        || read(memory,0x1f99c,4)!=0x1f46e || read(memory,0x1f9a0,4)!=1
        || read(memory,0x1f96c,4)!=0x1f964 || read(memory,0x1f970,4)!=0x1f8ec
        || static_cast<std::uint64_t>(graphics.display_base)+0x7d00U>0x1000000U
        || !matches(memory,0x405ea,0xc,"ced70f6a01cecad5c9c2a45f5358d8c4ec04670df8769b3b5b6047dcefc945ec")
        || !matches(memory,0x1fe6c,0xe,"93c1d6525f0f3366074ede0064a68436dd42b1c03525880000d3a758499d3bb9")
        || !matches(memory,0x1fe7a,0x64,"e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(memory,0x1fbe6,8,"bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory,0x1fc22,0xe8,"462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory,0x1f46e,0x2f8,"78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return std::nullopt;
    DeuterosShuttleDisplayCoordinateEon result;
    bool significant=false;
    auto digits=*value;
    unsigned divisor=1000;
    for(unsigned i=0;i<4;++i,divisor/=10) {
        const auto digit=digits/divisor;
        digits%=divisor;
        significant=significant || digit!=0 || i==3;
        result.glyphs[i]=static_cast<std::uint8_t>(significant ? '0'+digit : ' ');
    }
    NativeRuntimeEffectBatch batch{identity,true,{}};
    const auto add=[&](std::uint32_t at,W width,std::uint32_t data) {
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            NativeRuntimeByteOrder::big_endian,data});
    };
    for(unsigned x=0;x<4;++x) {
        const auto font=memory.read_linear_range(0x1f46eU+(result.glyphs[x]-0x20U)*8U,8);
        if (!font) return std::nullopt;
        for(unsigned row=0;row<8;++row) for(unsigned plane=0;plane<4;++plane) {
            const auto at=previous.cursor_after+x+row*0x28U+plane*0x1f40U;
            const auto bg=read(memory,0x1f8ecU+plane*2U,2), fg=read(memory,0x1f964U+plane*2U,2);
            if (!bg || !fg || !memory.read_linear_range(at,1)) return std::nullopt;
            const auto bits=(*font)[row];
            add(at,W::byte,((*bg)&static_cast<std::uint8_t>(~bits))|((*fg)&bits));
        }
    }
    result.cursor_after=previous.cursor_after+4;
    result.stop_before=0x405f6;
    add(0x1fe54,W::byte,0);
    add(0x1f974,W::longword,result.cursor_after);
    if (!memory.apply(batch).accepted) return std::nullopt;
    return result;
}

} // namespace eon
