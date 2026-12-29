#pragma once

#include "engine/deuteros_amiga_shuttle_display_command_eon.hpp"

namespace eon {

struct DeuterosShuttleDisplayNumberEon {
    std::uint32_t cursor_after=0, stop_before=0;
    std::array<std::uint8_t,2> glyphs{};
    std::uint8_t count=0;
};

// $405de loads the selected word and calls $1fe88. Admit decimal
// values through 99 and the ordinary four-plane glyph renderer.
[[nodiscard]] inline std::optional<DeuterosShuttleDisplayNumberEon>
advance_deuteros_shuttle_display_number_eon(const DeuterosShuttleDisplayCommandEon& command,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W=MemoryTransferElementWidth;
    const auto value=read(memory,0x222a0,2), flag=read(memory,0x1fe54,1);
    if (identity.empty() || !graphics.generation || command.stop_before!=0x405de
        || graphics.display_byte_count!=0x7d00 || !value || *value>99 || !flag || *flag>2
        || command.cursor!=graphics.display_base+0x29aU
        || read(memory,0x1f168,4)!=graphics.display_base || read(memory,0x1f974,4)!=command.cursor
        || read(memory,0x1f98c,1)!=0 || read(memory,0x1f98e,1)!=0
        || read(memory,0x1f99c,4)!=0x1f46e || read(memory,0x1f9a0,4)!=1
        || read(memory,0x1f96c,4)!=0x1f964 || read(memory,0x1f970,4)!=0x1f8ec
        || static_cast<std::uint64_t>(graphics.display_base)+0x7d00U>0x1000000U
        || !matches(memory,0x405de,0xc,"b3e1009c52db6e3fe77b4b2f1e64be2a16acef5e76b9d5d89af16dae881d129f")
        || !matches(memory,0x1fe88,0x20,"e2030ef525ebbe263034714963770e7ee9a74cb849f0b5df532c69f579c3d4c0")
        || !matches(memory,0x1fea8,0x36,"403b91aa579587ca205d941e39181972a27121d5c42389f58ca82f962178c3a0")
        || !matches(memory,0x1fbe6,8,"bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory,0x1fc22,0xe8,"462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory,0x1f46e,0x2f8,"78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return std::nullopt;
    DeuterosShuttleDisplayNumberEon result;
    // $1fea8 suppresses the leading zero entirely for flag 2.
    if (*value>=10) result.glyphs[result.count++]=static_cast<std::uint8_t>('0'+*value/10U);
    else if (*flag!=2) result.glyphs[result.count++]=static_cast<std::uint8_t>(*flag ? '0' : ' ');
    result.glyphs[result.count++]=static_cast<std::uint8_t>('0'+*value%10U);
    NativeRuntimeEffectBatch batch{identity,true,{}};
    const auto add=[&](std::uint32_t at,W width,std::uint32_t data) {
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            NativeRuntimeByteOrder::big_endian,data});
    };
    for(unsigned x=0;x<result.count;++x) {
        const auto font=memory.read_linear_range(0x1f46eU+(result.glyphs[x]-0x20U)*8U,8);
        if (!font) return std::nullopt;
        for(unsigned row=0;row<8;++row) for(unsigned plane=0;plane<4;++plane) {
            const auto at=command.cursor+x+row*0x28U+plane*0x1f40U;
            const auto bg=read(memory,0x1f8ecU+plane*2U,2), fg=read(memory,0x1f964U+plane*2U,2);
            if (!bg || !fg || !memory.read_linear_range(at,1)) return std::nullopt;
            const auto bits=(*font)[row];
            add(at,W::byte,((*bg)&static_cast<std::uint8_t>(~bits))|((*fg)&bits));
        }
    }
    result.cursor_after=command.cursor+result.count;
    result.stop_before=0x405ea;
    add(0x1fe54,W::byte,0);
    add(0x1f974,W::longword,result.cursor_after);
    if (!memory.apply(batch).accepted) return std::nullopt;
    return result;
}

} // namespace eon
