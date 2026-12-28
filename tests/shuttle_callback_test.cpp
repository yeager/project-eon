#include "engine/deuteros_amiga_shuttle_callback_eon.hpp"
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
    for (auto [addr,len] : {std::pair{0x302b8U,0x40U},{0x30002U,0xcU},{0x2fff8U,0xaU},
            {0x30b08U,0x26U},{0x3fbf8U,0xb8U},{0x3fb7aU,14U}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i-0x13000]);
    const auto put = [&](unsigned at,unsigned value,unsigned size) {
        for(unsigned i=0;i<size;++i) add(at+i,(value>>(8*(size-1-i)))&255);
    };
    put(0x19d30,0x1a376,4); put(0x1a376,1,4); put(0x3f752,0,1);
    put(0x3f7be,0xa5a0,2);
    for(unsigned i=0;i<28;++i) add(0x3f7c2+i,0);
    for(unsigned i=0;i<8;++i) add(0x222b2+i,0);
    put(0x22d34,0,2); put(0x309bd,0x55,1);
    assert(memory.apply(seed).accepted);
    const auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_callback_eon(memory,0x1a38e,"invalid"));
    assert(memory.checksum()==before);
    assert(eon::advance_deuteros_shuttle_callback_eon(memory,0x1a376,"callback"));
    using eon::deuteros_action_button_detail::read;
    assert(read(memory,0x222b2,4)==0x21982 && read(memory,0x222b6,4)==0);
    assert(read(memory,0x22d34,2)==7 && read(memory,0x309bd,1)==0);
    assert(read(memory,0x3f7be,2)==0xa5a3);
    assert(memory.read_linear_range(0x3f7c2,14)==memory.read_linear_range(0x3fb7a,14));
    assert(memory.read_linear_range(0x3f7d0,14)==memory.read_linear_range(0x3fb7a,14));
}
