#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_shuttle_response_step_eon.hpp"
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
    eon::NativeRuntimeEffectBatch source{"response-source",true,{}};
    using W=eon::MemoryTransferElementWidth;
    const auto put=[&](unsigned at,W width,unsigned value) {
        source.effects.push_back({source.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for(auto [at,size] : {std::pair{0x40638U,0x3cU},std::pair{0x1f238U,0x22U}})
        for(unsigned i=0;i<size;++i) put(at+i,W::byte,stage[at+i-0x13000]);
    put(0x1eed6,W::word,0); put(0x1bf36,W::word,0);
    for(unsigned i=0;i<21;++i) put(0x1eec0+i,W::byte,i);
    assert(memory.apply(source).accepted);
    const auto empty_before=memory.checksum();
    const auto empty=eon::advance_deuteros_shuttle_response_step_eon(0x40638,memory,"empty");
    assert(empty && empty->stop_before==0x40574 && !empty->color00);
    assert(memory.checksum()==empty_before);
    const auto update=[&](const std::string& id,unsigned response,unsigned state) {
        eon::NativeRuntimeEffectBatch batch{id,true,{
            {1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1eed6},W::word,eon::NativeRuntimeByteOrder::big_endian,2},
            {2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1eec0},W::byte,eon::NativeRuntimeByteOrder::big_endian,response},
            {3,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1bf36},W::word,eon::NativeRuntimeByteOrder::big_endian,state}}};
        assert(memory.apply(batch).accepted);
    };
    for(const auto [response,state,next,color] : {
            std::array<unsigned,4>{0x42,0,0x40574,0}, {0x43,0,0x40662,0xf00},
            {0x43,0x101,0x40662,0xf0}}) {
        const auto id=std::to_string(response)+"-"+std::to_string(state);
        update("update-"+id,response,state);
        const auto step=eon::advance_deuteros_shuttle_response_step_eon(0x40638,memory,"step-"+id);
        assert(step && step->response==response && step->stop_before==next);
        assert(step->color00.value_or(0)==color);
        assert((memory.read_linear_range(0x1eed6,2)==std::optional{std::vector<std::uint8_t>{0,1}}));
        if(response==0x43) {
            const auto word=state ^ 0x101;
            assert((memory.read_linear_range(0x1bf36,2)==std::optional{std::vector<std::uint8_t>{
                static_cast<std::uint8_t>(word>>8),static_cast<std::uint8_t>(word)}}));
        }
    }
    const auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_response_step_eon(0x40662,memory,"wrong-entry"));
    assert(memory.checksum()==before);
    update("repeat-start",0x43,0);
    const auto first=eon::advance_deuteros_shuttle_response_step_eon(0x40638,memory,"repeat-first");
    assert(first && first->stop_before==0x40662 && first->color00==0xf00);
    const auto set_response=[&](const std::string& id,unsigned response,unsigned pending) {
        eon::NativeRuntimeEffectBatch batch{id,true,{
            {1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1eec0},W::byte,eon::NativeRuntimeByteOrder::big_endian,response},
            {2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1eed6},W::word,eon::NativeRuntimeByteOrder::big_endian,pending}}};
        assert(memory.apply(batch).accepted);
    };
    set_response("repeat-nonmatch",0x42,1);
    const auto again=eon::advance_deuteros_shuttle_repeated_response_step_eon(*first,memory,"repeat-again");
    assert(again && again->stop_before==0x40662 && again->color00==first->color00);
    const auto empty_repeat_before=memory.checksum();
    const auto empty_repeat=eon::advance_deuteros_shuttle_repeated_response_step_eon(*again,memory,"repeat-empty");
    assert(empty_repeat && empty_repeat->stop_before==0x40662 && empty_repeat->color00==first->color00);
    assert(memory.checksum()==empty_repeat_before);
    set_response("repeat-match",0x43,1);
    const auto finish=eon::advance_deuteros_shuttle_repeated_response_step_eon(*again,memory,"repeat-finish");
    assert(finish && finish->stop_before==0x40574 && finish->color00==first->color00);
    assert((memory.read_linear_range(0x1bf36,2)==std::optional{std::vector<std::uint8_t>{1,1}}));
    const auto wrong_before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_repeated_response_step_eon(*finish,memory,"repeat-wrong"));
    assert(memory.checksum()==wrong_before);
}
