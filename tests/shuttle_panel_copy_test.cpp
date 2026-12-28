#include "engine/deuteros_amiga_shuttle_panel_copy_eon.hpp"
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
    for (auto [addr,len] : {std::pair{0x20b18U,8U},{0x1fb9aU,0x18U},{0x1fa00U,0x40U},
            {0x1c486U,2U},{0x1c7d1U,2U},{0x1fc22U,0xe8U},{0x1f46eU,0x2f8U},{0x3027aU,0x3eU}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i-0x13000]);
    const auto put = [&](unsigned at,unsigned value) {
        for(unsigned i=0;i<4;++i) add(at+i,(value>>(24-8*i))&255);
    };
    put(0x1f168,0x50000); put(0x1f97c,0x1c482); put(0x1f974,0x50005);
    for(unsigned i=0;i<8;++i) { add(0x1f8ec+i,i+1); add(0x1f964+i,15-i); }
    for(unsigned i=0;i<0x7d00;++i) { add(0x50000+i,(i*13+i/257)&255); add(0x256c0+i,0x55); }
    assert(memory.apply(seed).accepted);
    const eon::DeuterosShuttlePlanetTextEon planet{0x20b18,0,0x799da,
        "deuteros.amiga.shuttle-view.earth",4,0x50000,5};
    const auto checksum=memory.checksum();
    assert(!eon::finish_shuttle_panel_copy_eon(planet,0x60000,memory,"invalid"));
    assert(memory.checksum()==checksum);
    assert(eon::finish_shuttle_panel_copy_eon(planet,0x50000,memory,"copy"));
    const auto source=memory.read_linear_range(0x50000,0x7d00);
    assert(source);
    for(unsigned p=0;p<4;++p) for(unsigned y=0;y<120;++y) {
        const auto row=memory.read_linear_range(0x256e0+p*7680+y*64,64);
        assert(row);
        for(unsigned x=0;x<30;++x) assert((*row)[x]==(*source)[0x3a0+p*8000+y*40+x]);
        for(unsigned x=30;x<64;++x) assert((*row)[x]==0x55);
    }
}
