#include "engine/deuteros_amiga_shuttle_status_eon.hpp"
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
    const auto stage = disk.bytes(0x6e000, 0x6ca00);
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch seed{"seed",true,{}};
    const auto add = [&](unsigned at, unsigned value) {
        seed.effects.push_back({seed.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x30542U,0x3cU},{0x305bcU,0x22U},{0x3161cU,0x3aU},
            {0x1c3b8U,1U},{0x2d41aU,0x1eU},{0x30aceU,0x3aU}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i-0x13000]);
    const auto put = [&](unsigned at,unsigned value,unsigned size) {
        for(unsigned i=0;i<size;++i) add(at+i,(value>>(8*(size-1-i)))&255);
    };
    put(0x19d30,0x1a376,4); put(0x1a376,1,4); put(0x1a382,0,1);
    put(0x1a385,0,1); put(0x13006,0,2);
    for(unsigned i=0;i<0x7800;++i)
        if(i != 35 && i != 36) add(0x256c0+i,(i*13+i/64)&255);
    assert(memory.apply(seed).accepted);
    auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_status_eon(memory,0x1a38e,"invalid"));
    assert(memory.checksum()==before);
    auto old=memory;
    assert(eon::advance_deuteros_shuttle_status_eon(memory,0x1a376,"status"));
    using eon::deuteros_action_button_detail::read;
    assert(read(memory,0x1f98e,1)==1 && read(memory,0x1f994,4)==0x40
        && read(memory,0x1f998,4)==0x1e00);
    for(unsigned row=0;row<480;++row) for(unsigned x=0;x<64;++x) {
        const auto dest=0x256c0+row*64+x;
        const auto source=dest+(x<32?32:0);
        const auto expected=old.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,source});
        assert(memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,dest})==expected);
    }
}
