#include "engine/deuteros_amiga_shuttle_indexed_eon.hpp"
#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    assert(argc == 2);
    auto zip = eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip",
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533");
    auto image = zip.extract_asset_by_sha256("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    assert(image);
    eon::AmigaAdf disk(*image);
    const auto stage = disk.bytes(0x5b000, 0x7d000);
    for (auto [language, displacement, source] : {
            std::tuple{0xc33U,0xee8U,0x7836aU}, {0xd0cU,0xfd4U,0x143d4U}, {0xd22U,0x1025U,0x16ca5U}}) {
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch seed{"seed",true,{}};
    const auto add = [&](unsigned at, unsigned value) {
        seed.effects.push_back({seed.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x305d8U,0x44U},{0x1fbceU,0x18U},
            {0x1f9b8U,0x1aU},{0x1f9d2U,0x1aU},{0x1fa00U,0x40U},
            {0x1fb00U,0x3aU},{0x1c46cU,14U},{0x1f46eU,0x2f8U}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i]);
    const auto put = [&](unsigned at,unsigned value,unsigned size) {
        for(unsigned i=0;i<size;++i) add(at+i,(value>>(8*(size-1-i)))&255);
    };
    put(0x19d30,0x1a376,4); put(0x1a376,1,4); put(0x1a385,0,1);
    put(0x1f97c,0x1c482,4); put(0x1f168,0x90000,4);
    put(0x1f98e,1,1); put(0x1f98c,0,1); put(0x1f99c,0x1f46e,4); put(0x1f9a0,1,4);
    put(0x1f974,0x50000,4); put(0x1f978,0,4); put(0x1f96c,0,4); put(0x1f970,0,4);
    put(0x1c2c6,0x32,2);
    put(0x1c5da,language,2); put(0x1c614,displacement,2);
    const auto table = disk.bytes(source,8);
    for(unsigned i=0;i<table.size();++i)
        add((language==0xc33 ? 0x1d36aU : language==0xd0c ? 0x1d456U : 0x1d4a7U)+i,table[i]);
    for(unsigned i=0;i<8;++i) { add(0x1f94c+i,15-i); add(0x1f8ec+i,i); }
    for(unsigned i=0;i<0x7d00;++i) add(0x90000+i,0);
    assert(memory.apply(seed).accepted);
    const auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_indexed_eon(memory,0x1a38e,"invalid"));
    assert(memory.checksum()==before);
    assert(eon::advance_deuteros_shuttle_indexed_eon(memory,0x1a376,"indexed"));
    using eon::deuteros_action_button_detail::read;
    assert(read(memory,0x1f974,4)==0x90282 && read(memory,0x305ba,2)==0x32);
    assert(read(memory,0x1f96c,4)==0x1f964 && read(memory,0x1f970,4)==0x1f8ec);
    for(unsigned x=0;x<12;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
        const auto bits=stage[0x1f46e + (stage[0x1c46c+x]-0x20)*8+y];
        const auto expected=static_cast<unsigned char>(15-(2*p+1))&bits;
        assert(read(memory,0x90142+x+y*40+p*8000,1)==expected);
    }
    }
}
