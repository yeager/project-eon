#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_palette_sample_prefix.hpp"

#include <filesystem>
#include <stdexcept>
#include <tuple>

namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Millennium Amiga sample setup regression");
}
}

int main(int argc, char** argv) {
    require(argc==2);
    const auto archive=eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image=archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    require(image.has_value());
    const eon::AmigaAdf disk(*image);
    const auto stage=disk.bytes(0x6e000,0x24200);
    for (const auto& [command,mode,rate,busy] : {
            std::tuple{3U,10U,0x1234U,0U}, {0x80U,64U,0xffffU,0U},
            {0x7fU,64U,12U,255U}, {0xffU,1U,0x400U,0U}}) {
        eon::NativeRuntimeMemory memory;
        eon::NativeRuntimeEffectBatch init{"sample-fixture",true,{}};
        const auto put=[&](unsigned at,unsigned n,std::uint32_t value) {
            for(unsigned i=0;i<n;++i)
                init.effects.push_back({init.effects.size()+1,
                    {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at+i},
                    eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,
                    (value>>(8U*(n-i-1)))&255U});
        };
        for(unsigned i=0x867a;i<0x86dc;++i) put(0x41000+i,1,stage[i]);
        put(0x499e6,4,0x80000); put(0x80000,1,command);
        put(0x499dc,4,0x49b4e); put(0x499c6,1,0x21);
        put(0x4998d,1,0); put(0x499c7,1,0); put(0x499ee,1,0x5a);
        put(0x49982,2,mode); put(0x49f69,1,busy);
        put(0x49b4e,4,0x82000); put(0x49b56,2,0x20); put(0x49b58,2,rate);
        const unsigned pitch=(unsigned(stage[0x8a96])<<8U)|stage[0x8a97];
        put(0x49a96,2,pitch);
        require(memory.apply(init).accepted);
        const auto prefix=eon::millennium_amiga_palette_sample_prefix(stage,memory);
        const auto signed_word=command<128 ? command : (0xff00U|command);
        const auto volume=((signed_word*mode)&0xffffU)>>6U;
        require(prefix && prefix->next_instruction==0x496dc && prefix->volume==volume);
        require(prefix->sample_period==((pitch*rate>>10U)&0xffffU));
        require(memory.apply(prefix->effects).accepted);
        const auto byte=[&](unsigned at) {
            return memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,at});
        };
        require(byte(0x499ea)==0 && byte(0x499ed)==1 && byte(0x499ef)==0x5a);
        require(byte(0x49f5e)==0 && byte(0x49f5f)==8 && byte(0x49f60)==0x20);
        require(busy ? !byte(0xdff0b0) : byte(0xdff0b1)==8);
        auto altered=std::vector<std::uint8_t>(stage.begin(),stage.end());
        altered[0x867a]^=1;
        require(!eon::millennium_amiga_palette_sample_prefix(altered,memory));
    }
}
