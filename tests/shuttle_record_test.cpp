#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_shuttle_record_return_eon.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    assert(argc == 2);
    auto zip=eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip",
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533");
    auto image=zip.extract_asset_by_sha256("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    assert(image);
    eon::AmigaAdf disk(*image);
    auto stage=disk.bytes(0x6e000,0x6ca00);
    eon::NativeRuntimeMemory memory;
    assert(!eon::shuttle_record_prefix(memory, 0x1a376));
    assert(!eon::shuttle_record_prefix(memory, 0x1a377));
    eon::NativeRuntimeEffectBatch batch{"fixture",true,{}};
    auto add=[&](unsigned at, unsigned value) {
        batch.effects.push_back({batch.effects.size()+1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x3021aU,0x60U},std::pair{0x20a74U,4U}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i-0x13000]);
    add(0x1a38c,0x40); add(0x1a38d,0);
    add(0x1a379,0); add(0x1a37a,0); add(0x1a37b,0x17);
    assert(memory.apply(batch).accepted);
    auto result=eon::shuttle_record_prefix(memory,0x1a376);
    assert(result && result->draw && result->a2==0x1a38e && result->next==0x3023c);
    auto draw=eon::deuteros_shuttle_draw_prefix_eon(memory,0x1a376);
    assert(draw && draw->draw && draw->next==0x30244 && draw->d0_word==0
        && draw->d3_word==1 && draw->d6_word==0x8300 && draw->d7_word==0);
    assert(eon::finish_deuteros_shuttle_record_eon(memory,0x1a376,"finish"));
    const auto flags=memory.read_linear_range(0x222a6,2);
    assert(flags && (*flags)[0]==0x83 && (*flags)[1]==0x17);
    eon::NativeRuntimeEffectBatch clear{"clear-word",true,{}};
    clear.effects.push_back({1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1a38c},
        eon::MemoryTransferElementWidth::word,eon::NativeRuntimeByteOrder::big_endian,0x1234});
    assert(memory.apply(clear).accepted);
    result=eon::shuttle_record_prefix(memory,0x1a376);
    assert(result && !result->draw && result->word==0x1234 && result->next==0x30252);
    draw=eon::deuteros_shuttle_draw_prefix_eon(memory,0x1a376);
    assert(draw && !draw->draw && draw->next==0x30258 && !draw->d0_word
        && draw->d3_word==0 && draw->d5_word==0x400 && draw->d7_word==0xffff);
    eon::NativeRuntimeEffectBatch high{"high-word",true,{}};
    high.effects.push_back({1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1a38c},
        eon::MemoryTransferElementWidth::word,eon::NativeRuntimeByteOrder::big_endian,0xc123});
    assert(memory.apply(high).accepted);
    draw=eon::deuteros_shuttle_draw_prefix_eon(memory,0x1a376);
    assert(draw && draw->draw && draw->d0_word==2 && draw->d3_word==3);
    assert(!eon::shuttle_record_prefix(memory,0x1a375));
    assert(!eon::shuttle_record_prefix(memory,0x1a377));
    assert(!eon::shuttle_record_prefix(memory,0x1a4f6));
}
