#include "engine/deuteros_amiga_shuttle_name_eon.hpp"
#include "engine/deuteros_amiga_shuttle_return_label_eon.hpp"
#include "engine/deuteros_amiga_shuttle_input_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_outer_loop_eon.hpp"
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
    for (auto [selector, source, expected] : {
            std::tuple{0xc33U, 0x799daU, "Earth"}, {0xd0cU, 0x15958U, "Terre"}, {0xd22U, 0x181d8U, "Erde"}}) {
        eon::NativeRuntimeMemory memory;
        eon::NativeRuntimeEffectBatch seed{"seed",true,{}};
        const auto add = [&](unsigned at, unsigned value) {
            seed.effects.push_back({seed.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
        };
        const auto put = [&](unsigned at,unsigned value,unsigned size) {
            for(unsigned i=0;i<size;++i) add(at+i,(value>>(8*(size-1-i)))&255);
        };
        for (auto [addr,len] : {std::pair{0x3065eU,0x26U},{0x1ff08U,0xc0U},{0x1e882U,2U},
                {0x1fedeU,16U},{0x1feeeU,16U},{0x1f46eU,0x2f8U},{0x1fc22U,0xe8U}})
            for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i]);
        const auto original = disk.bytes(source,4);
        for(unsigned i=0;i<4;++i) add(0x1e9da+i,original[i]);
        put(0x19d30,0x1a376,4); put(0x1a378,1,2); put(0x1a382,0,1);
        put(0x1f168,0x90000,4); put(0x1f974,0x90290,4);
        put(0x1f98c,1,1); put(0x1f98e,1,1); put(0x1f99c,0x1f46e,4);
        put(0x1f9a0,1,4); put(0x1f96c,0x1f964,4); put(0x1f970,0x1f8ec,4);
        put(0x1c5da,selector,2);
        for(unsigned i=0;i<8;++i) add(0x1f964+i,15-i);
        for(unsigned i=0;i<0x7d00;++i) add(0x90000+i,0xa5);
        assert(memory.apply(seed).accepted);
        const auto checksum=memory.checksum();
        assert(!eon::advance_deuteros_shuttle_name_eon(memory,0x1a38e,"invalid"));
        assert(memory.checksum()==checksum);
        const auto result=eon::advance_deuteros_shuttle_name_eon(memory,0x1a376,"name");
        assert(result && result->stop_before==0x30694 && result->source_offset==source);
        const std::string name=expected;
        assert(result->glyph_count==name.size() && result->position==0x90290);
        using eon::deuteros_action_button_detail::read;
        assert(read(memory,0x1f974,4)==0x90290+name.size());
        for(unsigned x=0;x<name.size();++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
            const auto bits=stage[0x1f46e + (static_cast<unsigned char>(name[x])-0x20)*8+y];
            const auto pixel=(0xa5 & static_cast<unsigned char>(~bits)) | ((14-2*p)&bits);
            assert(read(memory,0x90290+x+y*40+p*8000,1)==pixel);
        }
    }
    {
        eon::NativeRuntimeMemory memory;
        eon::NativeRuntimeEffectBatch seed{"return-label-seed",true,{}};
        const auto add=[&](unsigned at,unsigned value) {
            seed.effects.push_back({seed.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
        };
        const auto put=[&](unsigned at,unsigned value,unsigned size) {
            for(unsigned i=0;i<size;++i) add(at+i,(value>>(8U*(size-1U-i)))&255U);
        };
        for(auto [at,size] : {std::pair{0x1c486U,2U},{0x1c4a8U,2U},{0x1c7d1U,2U},
                {0x1c888U,9U},{0x1fb9aU,0x18U},{0x1fa00U,0x40U},
                {0x1fc22U,0xe8U},{0x20af4U,0x2cU},{0x1f46eU,0x2f8U},
                {0x223e4U,12U},{0x40560U,0xa0U},{0x1f3e0U,0x18U},{0x2022aU,0xeU},
                {0x23e4eU,0xeU},{0x22bb4U,22U}})
            for(unsigned i=0;i<size;++i) add(at+i,stage[at+i]);
        put(0x1f168,0x90000,4); put(0x1f974,0x9010c,4);
        put(0x1f97c,0x1c482,4); put(0x1f98c,0,1); put(0x1f98e,0,1);
        put(0x1f99c,0x1f46e,4); put(0x1f9a0,1,4);
        put(0x1f96c,0x1f964,4); put(0x1f970,0x1f8ec,4);
        for(unsigned i=0;i<8;++i) { add(0x1f8ec+i,0); add(0x1f964+i,255); }
        for(unsigned i=0;i<0x7d00;++i) add(0x90000+i,0xa5);
        assert(memory.apply(seed).accepted);
        const auto result=eon::advance_shuttle_return_label_eon(memory,0x90000,"return-label");
        assert(result && result->position==0x9010d && result->stop_before==0x223e4);
        using eon::deuteros_action_button_detail::read;
        assert(read(memory,0x1f974,4)==0x90115);
        constexpr std::string_view text=" Shuttle ";
        for(unsigned x=0;x<text.size();++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
            const auto bits=stage[0x1f46eU+(static_cast<unsigned char>(text[x])-0x20U)*8U+y];
            assert(read(memory,0x9010cU+x+y*40U+p*0x1f40U,1)==bits);
        }
        eon::NativeRuntimeEffectBatch state{"shuttle-input-state",true,{}};
        const auto write=[&](unsigned at,unsigned value,unsigned size) {
            state.effects.push_back({state.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
                size==4 ? eon::MemoryTransferElementWidth::longword
                    : size==2 ? eon::MemoryTransferElementWidth::word : eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::big_endian,value});
        };
        write(0x1be86,2,1); write(0x222be,0,1); write(0x1be88,0x80000000,4);
        write(0x1be8c,0x13,4); write(0x1ee16,0,1); write(0x1ffd4,1,2);
        write(0x1ffd8,1,1); write(0x1ffd9,1,1);
        assert(memory.apply(state).accepted);
        const eon::DeuterosShuttleModeReturnEon mode{true,true,0x1fb9a,0x80000000,0x13};
        const auto held=eon::advance_shuttle_input_return_eon(mode,result,5,10,std::nullopt,10,memory);
        assert(held.accepted && held.waiting_for_release && held.stop_before==0x1f3ea);
        assert(!eon::advance_shuttle_input_return_eon(mode,result,5,10,held,10,memory).accepted);
        eon::NativeRuntimeEffectBatch release{"shuttle-input-release",true,{{1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1ffd4},
            eon::MemoryTransferElementWidth::word,eon::NativeRuntimeByteOrder::big_endian,0}}};
        assert(memory.apply(release).accepted);
        const auto resumed=eon::advance_shuttle_input_return_eon(mode,result,5,10,held,11,memory);
        assert(resumed.accepted && resumed.stop_before==0x4057a && read(memory,0x1ffd9,1)==0);
        eon::NativeRuntimeEffectBatch loop_state{"shuttle-loop-state",true,{}};
        const auto loop_write=[&](unsigned at,unsigned value,eon::MemoryTransferElementWidth width) {
            loop_state.effects.push_back({loop_state.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
                eon::NativeRuntimeByteOrder::big_endian,value});
        };
        using W=eon::MemoryTransferElementWidth;
        loop_write(0x20291,0,W::byte); loop_write(0x20290,0,W::byte);
        loop_write(0x1ffc8,12,W::word); loop_write(0x40414,3,W::word);
        loop_write(0x40410,123,W::longword); loop_write(0x1bf36,1,W::byte);
        assert(memory.apply(loop_state).accepted);
        const auto loop=eon::advance_shuttle_outer_loop_eon(resumed,memory);
        assert(loop.accepted && loop.stop_before==0x405d0);
        assert(read(memory,0x40414,2)==12 && read(memory,0x40410,4)==0);
    }
}
