#include "engine/deuteros_atari_startup_first_text.hpp"
#include "engine/deuteros_atari_startup_second_resource.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

namespace {
std::string footprint(std::vector<eon::AtariStartupTextByteWrite> writes) {
    std::sort(writes.begin(),writes.end(),[](const auto& a,const auto& b) {
        return a.address<b.address;
    });
    std::vector<std::uint8_t> pixels;
    for(std::size_t i=0;i<writes.size();++i) {
        if(i) assert(writes[i-1].address!=writes[i].address);
        pixels.push_back(writes[i].value);
    }
    return eon::to_hex(eon::sha256(pixels));
}
}

int main(int argc,char** argv) {
    if(argc!=3 || !std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2])) return 77;
    const auto d1=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    const auto d2=eon::extract_verified_asset_by_sha256(argv[2],
        "7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d",
        "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193");
    assert(d1 && d2);
    const eon::AtariPostWaitExit exit{9,4,0x1000,1,0x1e00,0,0x80,0,{}};
    const auto reload=eon::reload_atari_post_wait_intro(*d1,exit,0xb000,0x71100);
    assert(reload);
    constexpr std::uint32_t cursors[]={0x75c90,0x75c98,0x75c89};
    constexpr std::uint32_t lines[]={0x75c29,0x75c28,0x75c29};
    for(unsigned selection=1;selection<=3;++selection) {
        auto ram=eon::AtariReloadRam::from_cold_reload(*d1,*reload,0x800,0x12345678);
        auto machine=eon::AtariReloadMenuMachine::from_initial_loader(
            *d1,0xb000,0x71100,0,eon::AtariRamConfiguration::one_mebibyte());
        assert(ram && machine);
        auto menu=eon::AtariReloadMenuContinuation::begin(*d1,*reload,*machine);
        assert(menu);
        menu->menu().poll(); menu->menu().set_number_make(selection+1); menu->menu().poll();
        assert(menu->begin_choice() && menu->select_disk2(*d2));
        assert(!menu->poll_disk_key(false));
        const auto load=menu->poll_disk_key(true);
        assert(load && eon::AtariReloadMediaProjection::apply_menu(*ram,*d1,*d2,*load));
        assert(eon::AtariReloadVblPrefix::install_from_source(*ram));
        assert(eon::AtariReloadMediaProjection::apply_graphics(*ram,*d2,*load));
        assert(!eon::AtariStartupFirstTextProjection::project(*ram));
        machine->selection_25d8=selection; machine->workspace_25dc=0xc8000;
        const auto config=eon::AtariRamConfiguration::one_mebibyte();
        assert(eon::AtariStartupFirstTextProjection::project_prelude(*ram,*machine));
        assert(!eon::AtariStartupFirstTextProjection::project_prelude(*ram,*machine));
        const auto cursor=ram->read(0x178dc,4), line=ram->read(0x178e0,4);
        const auto flag=ram->read(0x178f4,1);
        const auto longword=[](std::span<const std::uint8_t> b) {
            return (std::uint32_t(b[0])<<24U)|(std::uint32_t(b[1])<<16U)
                |(std::uint32_t(b[2])<<8U)|b[3];
        };
        assert(cursor && line && flag && (*flag)[0]==0xff);
        assert(longword(*cursor)==cursors[selection-1] && longword(*line)==lines[selection-1]);
        assert(eon::AtariStartupEntryProjection::project(*ram,config));
        assert(!eon::AtariStartupFirstTextProjection::project_prelude(*ram,*machine));
        assert(eon::AtariStartupFirstResourceProjection::project(*ram,*machine));
        assert(eon::AtariStartupSecondResourceProjection::project(*ram));
        const auto result=eon::AtariStartupFirstTextProjection::project(*ram);
        assert(result && result->stop_before==0x18fd6);
        assert(result->prelude_cursor==cursors[selection-1] && result->prelude_line==lines[selection-1]);
        assert(result->string_writes.size()==256 && result->compressed_writes.size()==224);
        assert(footprint(result->string_writes)==
            "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1");
        assert(footprint(result->compressed_writes)==
            "e00d624f621d3f6d0d0080dffc361e3ae34cdf224981e7509ba9aab1d2b29daa");
        assert(!eon::AtariStartupFirstTextProjection::project(*ram));
    }
}
