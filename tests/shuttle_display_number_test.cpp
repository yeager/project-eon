#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_shuttle_display_number_eon.hpp"
#include <cassert>
#include <filesystem>

int main(int argc,char** argv) {
    assert(argc==2);
    auto zip=eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip",
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533");
    auto image=zip.extract_asset_by_sha256("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    assert(image);
    eon::AmigaAdf disk(*image);
    const auto stage=disk.bytes(0x6e000,0x6ca00);
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch source{"number-source",true,{}};
    using W=eon::MemoryTransferElementWidth;
    const auto put=[&](unsigned at,W width,unsigned value) {
        source.effects.push_back({source.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for(auto [at,size] : {std::pair{0x405deU,0xcU},std::pair{0x1fe88U,0x20U},
            std::pair{0x1fea8U,0x36U},std::pair{0x1fbe6U,8U},
            std::pair{0x1fc22U,0xe8U},std::pair{0x1f46eU,0x2f8U}})
        for(unsigned i=0;i<size;++i) put(at+i,W::byte,stage[at+i-0x13000]);
    put(0x1f168,W::longword,0x50000); put(0x1f974,W::longword,0x5029a);
    put(0x1f99c,W::longword,0x1f46e); put(0x1f9a0,W::longword,1);
    put(0x1f96c,W::longword,0x1f964); put(0x1f970,W::longword,0x1f8ec);
    put(0x1f98c,W::byte,0); put(0x1f98e,W::byte,0); put(0x1fe54,W::byte,0);
    put(0x222a0,W::word,0);
    for(unsigned x=0;x<2;++x) for(unsigned row=0;row<8;++row)
        for(unsigned plane=0;plane<4;++plane) {
            put(0x5029a+x+row*40+plane*0x1f40,W::byte,0);
            if (!x && !row) {
                put(0x1f8ec+plane*2,W::word,0);
                put(0x1f964+plane*2,W::word,0xffff);
            }
        }
    assert(memory.apply(source).accepted);
    eon::DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation=1; graphics.display_base=0x50000;
    const eon::DeuterosShuttleDisplayCommandEon command{0x5029a,0x405de};
    const auto update=[&](const std::string& id,unsigned value,unsigned flag) {
        eon::NativeRuntimeEffectBatch batch{id,true,{
            {1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x222a0},W::word,eon::NativeRuntimeByteOrder::big_endian,value},
            {2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1fe54},W::byte,eon::NativeRuntimeByteOrder::big_endian,flag},
            {3,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1f974},W::longword,eon::NativeRuntimeByteOrder::big_endian,0x5029a}}};
        assert(memory.apply(batch).accepted);
    };
    for(const auto [value,flag,count,first,last] : {
            std::array<unsigned,5>{0,0,2,' ','0'}, {7,1,2,'0','7'},
            {7,2,1,'7',0}, {42,0,2,'4','2'}, {99,0,2,'9','9'}}) {
        const auto id=std::to_string(value)+"-"+std::to_string(flag);
        update("update-"+id,value,flag);
        const auto result=eon::advance_deuteros_shuttle_display_number_eon(command,graphics,memory,"number-"+id);
        assert(result && result->stop_before==0x405ea && result->count==count
            && result->glyphs[0]==first && result->cursor_after==0x5029a+count);
        if(count==2) assert(result->glyphs[1]==last);
        for(unsigned x=0;x<count;++x) for(unsigned row=0;row<8;++row)
            for(unsigned plane=0;plane<4;++plane) {
                const auto pixel=memory.read_linear_range(0x5029a+x+row*40+plane*0x1f40,1);
                const auto bits=stage[0x1f46e + (result->glyphs[x]-0x20)*8+row-0x13000];
                assert(pixel && (*pixel)[0]==bits);
            }
    }
    update("update-invalid",100,0);
    const auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_display_number_eon(command,graphics,memory,"invalid"));
    assert(memory.checksum()==before);
}
