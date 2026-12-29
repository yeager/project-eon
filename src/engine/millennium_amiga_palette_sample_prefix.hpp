#pragma once

#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"

#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteSamplePrefix {
    NativeRuntimeEffectBatch effects;
    std::uint16_t volume = 0, sample_period = 0;
    std::uint32_t next_instruction = 0;
};

// The second channel's positive command, through the local sample setup.
// Hardware writes are represented in owned memory under the Eon policy.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteSamplePrefix>
millennium_amiga_palette_sample_prefix(std::span<const std::uint8_t> stage,
    const NativeRuntimeMemory& memory) {
    if (stage.size()!=0x24200 || to_hex(sha256(stage))!=
        "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c")
        return std::nullopt;
    const auto read=[&](std::uint32_t a,unsigned n)->std::optional<std::uint32_t> {
        std::uint32_t v=0;
        for(unsigned i=0;i<n;++i) {
            const auto b=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,a+i});
            if(!b) return std::nullopt;
            v=(v<<8U)|*b;
        }
        return v;
    };
    for(unsigned i=0x867a;i<0x86dc;++i)
        if(read(0x41000U+i,1)!=stage[i]) return std::nullopt;
    const auto pointer=read(0x499e6,4), descriptor=read(0x499dc,4);
    const auto command=read(0x499c6,1), offset=read(0x4998d,1), channel_offset=read(0x499c7,1);
    const auto channel_flags=read(0x499ee,1), mode=read(0x49982,2), busy=read(0x49f69,1);
    if(!pointer || *pointer>=0xffffffU || !descriptor || *descriptor!=0x49b4e
        || command!=0x21 || !offset || !channel_offset || !channel_flags || !mode || !busy)
        return std::nullopt;
    const auto sample_command=read(*pointer,1), sample=read(*descriptor,4);
    const auto length=read(*descriptor+8,2), rate=read(*descriptor+10,2);
    const auto index=(*command+*offset+*channel_offset)&255U;
    const auto pitch=read(0x49a54U+index*2U,2);
    if(!sample_command || !sample || !length || !rate || !pitch) return std::nullopt;
    const auto signed_word=static_cast<std::uint16_t>(static_cast<std::int16_t>(
        static_cast<std::int8_t>(*sample_command)));
    const auto volume=static_cast<std::uint16_t>(((signed_word * *mode)&0xffffU)>>6U);
    const auto period=static_cast<std::uint16_t>(((std::uint32_t(*pitch)* *rate)>>10U)&0xffffU);
    MillenniumAmigaPaletteSamplePrefix result{{"millennium-amiga-palette-sample",true,{}},
        volume,period,0x496dc};
    const auto write=[&](std::uint32_t a,MemoryTransferElementWidth width,std::uint32_t v) {
        result.effects.effects.push_back({result.effects.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,a},width,NativeRuntimeByteOrder::big_endian,v});
    };
    using W=MemoryTransferElementWidth;
    write(0x499ea,W::longword,*pointer+1);
    write(0x499ef,W::byte,*channel_flags);
    write(0x49f5e,W::longword,*sample);
    write(0x49f62,W::word,*length);
    write(0x49f66,W::word,volume);
    write(0x49f64,W::word,period);
    if(!*busy) {
        write(0xdff0b0,W::longword,*sample);
        write(0xdff0b4,W::word,*length);
        write(0xdff0b8,W::word,volume);
        write(0xdff0b6,W::word,period);
    }
    return result;
}

} // namespace eon
