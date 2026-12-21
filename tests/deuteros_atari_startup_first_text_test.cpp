#include "engine/deuteros_atari_startup_first_text.hpp"
#include "engine/deuteros_atari_startup_second_resource.hpp"
#include "engine/deuteros_atari_startup_score.hpp"
#include "engine/deuteros_atari_startup_palette.hpp"
#include "engine/deuteros_atari_startup_sound_dispatch.hpp"
#include "engine/deuteros_atari_startup_tail.hpp"
#include "engine/deuteros_atari_startup_numeric.hpp"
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
        assert(!eon::AtariStartupScoreProjection::project(*ram));
        assert(eon::AtariStartupScoreProjection::prepare(*ram));
        assert(!eon::AtariStartupScoreProjection::prepare(*ram));
        assert(eon::AtariStartupSpriteDrawProjection::project(*ram));
        assert(eon::AtariStartupScoreProjection::project(*ram));
        assert(!eon::AtariStartupScoreProjection::project(*ram));
        std::vector<eon::AtariStartupTextByteWrite> score;
        const auto append=[&](std::uint32_t a) {
            const auto value=ram->read(a,1);
            assert(value);
            score.push_back({a,(*value)[0]});
        };
        for(unsigned plane=0;plane<4;++plane)
            for(unsigned row=0;row<16;++row)
                for(unsigned col=0;col<3;++col)
                    for(unsigned byte=0;byte<2;++byte)
                        append(0x71100+184*160+plane*2+row*160+col*8+byte);
        for(unsigned i=0;i<12;++i) {
            if(!(0xbc1U&(1U<<i)) && (i==6 || i==7)) continue;
            const auto pos=ram->read(0x18b94+i*4,2);
            assert(pos);
            const unsigned high=(*pos)[0], low=(*pos)[1];
            const auto dst=0x71100+(high&0x7eU)*4+(high&1U)+low*160;
            for(unsigned row=0;row<16;++row) {
                auto at=dst+row*160;
                for(unsigned col=0;col<3;++col) {
                    for(unsigned plane=0;plane<4;++plane) append(at+plane*2);
                    ++at;
                    if(!(at&1U)) at+=6;
                }
            }
        }
        assert(score.size()==2688 && footprint(score)==
            "22bd950fe45d7d830cf5fb7bdd1034921c0b7f35bf2db737fb3c2bd243c237f7");
        assert(!eon::AtariStartupPaletteProjection::project(*ram));
        const auto repeated=eon::AtariStartupSpriteDrawProjection::project_repeat(*ram);
        assert(repeated && repeated->stop_before_address==0x171dc
            && repeated->blits==8 && repeated->written_bytes==1536);
        assert(!eon::AtariStartupSpriteDrawProjection::project_repeat(*ram));
        std::vector<eon::AtariStartupTextByteWrite> sprites;
        for(unsigned i=0;i<8;++i) {
            const auto pos=ram->read(0x18b6c+i*4,2);
            assert(pos);
            const unsigned high=(*pos)[0], low=(*pos)[1];
            const auto dst=0x71100+(high&0x7eU)*4+(high&1U)+low*160;
            for(unsigned row=0;row<16;++row) {
                auto at=dst+row*160;
                for(unsigned col=0;col<3;++col) {
                    for(unsigned plane=0;plane<4;++plane) {
                        const auto a=at+plane*2;
                        const auto value=ram->read(a,1);
                        assert(value);
                        sprites.push_back({a,(*value)[0]});
                    }
                    ++at;
                    if(!(at&1U)) at+=6;
                }
            }
        }
        assert(sprites.size()==1536 && footprint(sprites)==
            "45ba187fe0c6fc7239b7994aad486a1e667167ad44a94d40c6e36a64504037bf");
        const auto palette=eon::AtariStartupPaletteProjection::project(*ram);
        assert(palette && palette->trap_pc==0x2c120 && palette->return_pc==0x2c122
            && palette->selector==6 && palette->source_pointer==0x1447a);
        assert(eon::to_hex(eon::sha256(palette->source_bytes))==
            "2dc8f663059fdafb783e2b2a32514cf1ff973023491311cca3c6d1d4260f24e5");
        assert(!eon::AtariStartupPaletteProjection::project(*ram));
        eon::AtariStartupSetpaletteService setpalette;
        assert(setpalette.request(*ram,*palette));
        assert(eon::AtariStartupResource1eProjection::project(*ram));
        assert(eon::AtariStartupSoundPrefixProjection::project(*ram));
        assert(eon::AtariStartupSoundDispatchProjection::project_next(*ram,0));
        assert(eon::AtariStartupSoundDispatchProjection::project_next(*ram,0x36));
        assert(eon::AtariStartupSoundDispatchProjection::project_next(*ram,0x37));
        assert(eon::AtariStartupSoundDispatchProjection::project_counter(*ram));
        assert(!eon::AtariStartupTailProjection::project(*ram));
        assert(!eon::AtariStartupScoreProjection::project_repeat(*ram));
        assert(!eon::AtariStartupNumericProjection::project(*ram));
        assert(eon::AtariStartupPostResourcePrefixProjection::project(*ram));
        assert(eon::AtariStartupTailProjection::project(*ram));
        assert(!eon::AtariStartupTailProjection::project(*ram));
        const auto enabled=ram->read(0xb7f6,1), score_ptr=ram->read(0x1a412,4);
        assert(enabled && (*enabled)[0]==1 && score_ptr && (*score_ptr)[0]==0
            && (*score_ptr)[1]==1 && (*score_ptr)[2]==0x96 && (*score_ptr)[3]==0x7e);
        assert(eon::AtariStartupScoreProjection::project_repeat(*ram));
        assert(!eon::AtariStartupScoreProjection::project_repeat(*ram));
        const auto numeric=eon::AtariStartupNumericProjection::project(*ram);
        assert(numeric && numeric->stop_before_address==0x171e4 && numeric->writes.size()==320);
        assert(footprint(numeric->writes)==
            "a023124b037b3dfc4acdb1fe8a2d66e7ce5fc40496b05d9d29febd7a42c711ef");
        const auto cursor_end=ram->read(0x178dc,4), coord=ram->read(0x17a54,2);
        const auto pad=ram->read(0x17e0a,1), foreground=ram->read(0x178d4,8);
        assert(cursor_end && longword(*cursor_end)==0x786b0);
        assert(coord && (*coord)[0]==8 && (*coord)[1]==47 && pad && (*pad)[0]==0);
        assert(foreground && longword(foreground->first(4))==0x178cc
            && longword(foreground->subspan(4))==0x17854);
        assert(!eon::AtariStartupNumericProjection::project(*ram));
        for(auto& write:score) {
            const auto value=ram->read(write.address,1);
            assert(value);
            write.value=(*value)[0];
        }
        assert(footprint(score)=="22bd950fe45d7d830cf5fb7bdd1034921c0b7f35bf2db737fb3c2bd243c237f7");
    }
}
