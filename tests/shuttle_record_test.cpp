#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_shuttle_record_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_record_address_eon.hpp"
#include "engine/deuteros_amiga_shuttle_display_command_eon.hpp"
#include "engine/deuteros_amiga_shuttle_display_dispatch_eon.hpp"
#include "engine/deuteros_amiga_shuttle_display_stream_eon.hpp"
#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"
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
    {
        eon::NativeRuntimeMemory command_memory;
        eon::NativeRuntimeEffectBatch source{"command-source",true,{}};
        auto put=[&](unsigned at,unsigned value) {
            source.effects.push_back({source.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
        };
        for(auto [at,size] : {std::pair{0x405d0U,14U},std::pair{0x1f9a4U,10U},
                std::pair{0x1fa06U,0x24U},std::pair{0x1fa28U,0x18U},
                std::pair{0x1fb00U,0x3aU},std::pair{0x1f9b8U,0x18U},std::pair{0x1f9d2U,0x1aU}})
            for(unsigned i=0;i<size;++i) {
                if (at==0x1fa28U && i<2) continue;
                put(at+i,stage[at+i-0x13000]);
            }
        put(0x1bf36,1); put(0x1f98e,0);
        for(unsigned i=0;i<4;++i) {
            put(0x1f168+i,(0x50000U>>(24-8*i))&255U);
            put(0x1f974+i,0); put(0x1f96c+i,0); put(0x1f970+i,0);
        }
        put(0x5029a,0);
        assert(command_memory.apply(source).accepted);
        eon::DeuterosShuttleInputReturnEon previous;
        previous.accepted=true; previous.generation=1; previous.event_count=1; previous.stop_before=0x405d0;
        auto rejected=command_memory;
        const auto before=rejected.checksum();
        previous.stop_before=0x40638;
        assert(!eon::advance_deuteros_shuttle_display_command_eon(previous,rejected,"bad-command"));
        assert(rejected.checksum()==before);
        previous.stop_before=0x405d0;
        const auto command=eon::advance_deuteros_shuttle_display_command_eon(previous,command_memory,"command");
        assert(command && command->cursor==0x5029a && command->stop_before==0x405de);
        assert((command_memory.read_linear_range(0x1f974,4)==
            std::optional{std::vector<std::uint8_t>{0,5,2,0x9a}}));
        assert((command_memory.read_linear_range(0x1f96c,4)==
            std::optional{std::vector<std::uint8_t>{0,1,0xf9,0x64}}));
        assert((command_memory.read_linear_range(0x1f970,4)==
            std::optional{std::vector<std::uint8_t>{0,1,0xf8,0xec}}));
    }
    {
        eon::NativeRuntimeMemory addresses;
        eon::NativeRuntimeEffectBatch source{"address-source",true,{}};
        auto put=[&](unsigned at,unsigned value) {
            source.effects.push_back({source.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
        };
        for(unsigned i=0;i<0x24;++i) put(0x30118+i,stage[0x30118+i-0x13000]);
        for(unsigned i=0;i<4;++i) put(0x19d34+i,(0x19e04U>>(24-8*i))&255U);
        put(0x19e09,0);
        for(unsigned i=0;i<16*0x18;++i) put(0x1a376+i,0);
        assert(addresses.apply(source).accepted);
        auto change=[&](const std::string& id,unsigned at,unsigned value) {
            eon::NativeRuntimeEffectBatch update{id,true,{}};
            update.effects.push_back({1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
            assert(addresses.apply(update).accepted);
        };
        for(unsigned i=0;i<16;++i) {
            change("address-index-"+std::to_string(i),0x19e09,i);
            const auto before=addresses.checksum();
            const auto selected=eon::deuteros_shuttle_record_address_eon(addresses);
            assert(selected && selected->index==i && selected->address==0x1a376+i*0x18);
            assert(addresses.checksum()==before);
        }
        change("address-invalid-index",0x19e09,16);
        assert(!eon::deuteros_shuttle_record_address_eon(addresses));
        change("address-valid-index",0x19e09,0);
        change("address-other-map",0x19d37,0x06);
        change("address-other-index",0x19e0b,7);
        const auto other=eon::deuteros_shuttle_record_address_eon(addresses);
        assert(other && other->index==7 && other->address==0x1a376+7*0x18);
        change("address-invalid-map",0x19d37,0x05);
        assert(!eon::deuteros_shuttle_record_address_eon(addresses));
        change("address-restore-map",0x19d37,0x04);
        change("address-invalid-code",0x3011e,0);
        assert(!eon::deuteros_shuttle_record_address_eon(addresses));
    }
    eon::NativeRuntimeMemory memory;
    assert(!eon::shuttle_record_prefix(memory, 0x1a376));
    assert(!eon::shuttle_record_prefix(memory, 0x1a377));
    eon::NativeRuntimeEffectBatch batch{"fixture",true,{}};
    auto add=[&](unsigned at, unsigned value) {
        batch.effects.push_back({batch.effects.size()+1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x3021aU,0x60U},std::pair{0x20a74U,4U},
            std::pair{0x20aa6U,0x56U},std::pair{0x20b20U,0x1cU},std::pair{0x20b60U,0x10U}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i-0x13000]);
    add(0x1be86,2); add(0x19d48,13);
    for(unsigned i=0;i<8;++i) add(0x1be88+i,0);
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
    auto dispatch=eon::advance_deuteros_shuttle_display_dispatch_eon(memory,"dispatch");
    assert(dispatch.accepted && dispatch.changed && dispatch.next==0x20ae2
        && dispatch.value==0x8000000d && dispatch.detail==0x13);
    eon::NativeRuntimeEffectBatch stream_seed{"stream-seed",true,{}};
    auto seed = [&](unsigned at, unsigned value) {
        stream_seed.effects.push_back({stream_seed.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x20ae2U,0x3aU},std::pair{0x1fb9aU,0x18U},
            std::pair{0x1fa00U,0x40U},std::pair{0x1fb00U,0x3aU},
            std::pair{0x1f9b8U,0x34U},std::pair{0x1fe3cU,0x18U},
            std::pair{0x1fbe6U,8U},std::pair{0x1fc22U,0xe8U},
            std::pair{0x1f46eU,8U},std::pair{0x1d0b5U,14U}})
        for(unsigned i=0;i<len;++i) seed(addr+i,stage[addr+i-0x13000]);
    seed(0x1c5da,0x0c); seed(0x1c5db,0x33);
    auto longword = [&](unsigned at,unsigned value) {
        for(unsigned i=0;i<4;++i) seed(at+i,(value>>(24-8*i))&255);
    };
    longword(0x1f97c,0x1c482); seed(0x1f98e,0);
    longword(0x1f99c,0x1f46e); longword(0x1f9a0,1);
    longword(0x1f168,0x50000); longword(0x1f96c,0x1f964);
    for(unsigned i=0;i<8;++i) { seed(0x1f8ec+i,i+1); seed(0x1f964+i,0); }
    for(unsigned i=0;i<0x7d00;++i) seed(0x50000+i,0);
    assert(memory.apply(stream_seed).accepted);
    const auto before=memory.checksum();
    assert(!eon::advance_shuttle_display_stream_eon(dispatch,0x60000,memory,"invalid"));
    assert(memory.checksum()==before);
    assert(eon::advance_shuttle_display_stream_eon(dispatch,0x50000,memory,"stream")==0x1ff08);
    const auto cursor=0x50000+stage[0x1d0b7-0x13000]*0xa0+stage[0x1d0b6-0x13000];
    assert(memory.read_linear_range(cursor,1)==std::optional{std::vector<std::uint8_t>{2}});
    eon::NativeRuntimeEffectBatch planet_seed{"planet-seed",true,{}};
    auto planet_byte = [&](unsigned at,unsigned value) {
        planet_seed.effects.push_back({planet_seed.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x1ff08U,0xc0U},std::pair{0x1e882U,2U},
            std::pair{0x1e9daU,4U},std::pair{0x1fedeU,32U},std::pair{0x1f46eU,0x2f8U}})
        for(unsigned i=0;i<len;++i) planet_byte(addr+i,stage[addr+i-0x13000]);
    planet_byte(0x19d48,0);
    assert(memory.apply(planet_seed).accepted);
    dispatch=eon::advance_deuteros_shuttle_display_dispatch_eon(memory,"dispatch-earth");
    assert(dispatch.accepted && dispatch.value==0x80000000);
    const auto planet=eon::advance_shuttle_planet_text_eon(dispatch,0x50000,memory,"earth");
    assert(planet && planet->stop_before==0x20b18 && planet->text_key=="deuteros.amiga.shuttle-view.earth");
    assert((memory.read_linear_range(0x1f974,4)==std::optional{std::vector<std::uint8_t>{
        0,5,static_cast<std::uint8_t>((cursor+5)>>8),static_cast<std::uint8_t>(cursor+5)}}));
    dispatch=eon::advance_deuteros_shuttle_display_dispatch_eon(memory,"dispatch-again");
    assert(dispatch.accepted && !dispatch.changed && dispatch.next==0x3027a);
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
