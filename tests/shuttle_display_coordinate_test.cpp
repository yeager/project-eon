#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_shuttle_display_coordinate_eon.hpp"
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
    eon::NativeRuntimeEffectBatch source{"coordinate-source",true,{}};
    using W=eon::MemoryTransferElementWidth;
    const auto put=[&](unsigned at,W width,unsigned value) {
        source.effects.push_back({source.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for(auto [at,size] : {std::pair{0x405eaU,0xcU},std::pair{0x1fe6cU,0xeU},
            std::pair{0x1fe7aU,0x64U},std::pair{0x1fbe6U,8U},
            std::pair{0x1fc22U,0xe8U},std::pair{0x1f46eU,0x2f8U}})
        for(unsigned i=0;i<size;++i) put(at+i,W::byte,stage[at+i-0x13000]);
    put(0x1f168,W::longword,0x50000); put(0x1f974,W::longword,0x5029c);
    put(0x1f99c,W::longword,0x1f46e); put(0x1f9a0,W::longword,1);
    put(0x1f96c,W::longword,0x1f964); put(0x1f970,W::longword,0x1f8ec);
    put(0x1f98c,W::byte,0); put(0x1f98e,W::byte,0); put(0x1fe54,W::byte,0);
    put(0x1ffc8,W::word,0);
    for(unsigned x=0;x<4;++x) for(unsigned row=0;row<8;++row)
        for(unsigned plane=0;plane<4;++plane) {
            put(0x5029c+x+row*40+plane*0x1f40,W::byte,0);
            if(!x && !row) {
                put(0x1f8ec+plane*2,W::word,0);
                put(0x1f964+plane*2,W::word,0xffff);
            }
        }
    assert(memory.apply(source).accepted);
    eon::DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation=1; graphics.display_base=0x50000;
    const eon::DeuterosShuttleDisplayNumberEon previous{0x5029c,0x405ea,{'0','0'},2};
    const auto update=[&](const std::string& id,unsigned value) {
        eon::NativeRuntimeEffectBatch batch{id,true,{
            {1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1ffc8},W::word,eon::NativeRuntimeByteOrder::big_endian,value},
            {2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1f974},W::longword,eon::NativeRuntimeByteOrder::big_endian,0x5029c}}};
        assert(memory.apply(batch).accepted);
    };
    for(const auto [value,expected] : {std::pair{0U,"   0"}, {7U,"   7"}, {10U,"  10"},
            {1234U,"1234"}, {9999U,"9999"}}) {
        const auto id=std::to_string(value);
        update("update-"+id,value);
        const auto result=eon::advance_deuteros_shuttle_display_coordinate_eon(previous,graphics,memory,"coordinate-"+id);
        assert(result && result->cursor_after==0x502a0 && result->stop_before==0x405f6);
        for(unsigned x=0;x<4;++x) {
            assert(result->glyphs[x]==expected[x]);
            for(unsigned row=0;row<8;++row) for(unsigned plane=0;plane<4;++plane) {
                const auto pixel=memory.read_linear_range(0x5029c+x+row*40+plane*0x1f40,1);
                const auto bits=stage[0x1f46e + (expected[x]-0x20)*8+row-0x13000];
                assert(pixel && (*pixel)[0]==bits);
            }
        }
    }
    update("update-invalid",10000);
    const auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_display_coordinate_eon(previous,graphics,memory,"invalid"));
    assert(memory.checksum()==before);
    update("update-valid",42);
    auto wrong=previous;
    wrong.stop_before=0x405f6;
    const auto valid_before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_display_coordinate_eon(wrong,graphics,memory,"wrong-return"));
    assert(memory.checksum()==valid_before);
}
