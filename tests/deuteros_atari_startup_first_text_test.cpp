#define EON_ATARI_RAM_TEST_CLOCK
#include "engine/deuteros_atari_startup_first_text.hpp"
#include "engine/deuteros_atari_reload_vbl_initial_services.hpp"
#include "engine/deuteros_atari_reload_vbl_next_services.hpp"
#include "engine/deuteros_atari_startup_vbl_sound.hpp"
#include "engine/deuteros_atari_startup_vbl_return.hpp"
#include "engine/deuteros_atari_startup_second_resource.hpp"
#include "engine/deuteros_atari_startup_score.hpp"
#include "engine/deuteros_atari_startup_palette.hpp"
#include "engine/deuteros_atari_startup_sound_dispatch.hpp"
#include "engine/deuteros_atari_startup_tail.hpp"
#include "engine/deuteros_atari_startup_numeric.hpp"
#include "engine/deuteros_atari_startup_clock_seed.hpp"
#include "engine/deuteros_atari_startup_clock_map.hpp"
#include "engine/deuteros_atari_startup_map_to_cursor.hpp"
#include "engine/deuteros_atari_startup_sidebar_modal.hpp"
#include "engine/deuteros_atari_startup_production_graphics.hpp"
#include "engine/deuteros_atari_startup_map_continuation.hpp"
#include "engine/deuteros_atari_startup_post_resource_prefix.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

namespace eon {
class AtariStartupTestClock {
public:
    static void set(AtariReloadRam& ram,std::uint32_t clock) { ram.longword(0x18850,clock); }
    static void invalidate_planet(AtariReloadRam& ram) { ram.longword(0x11d1e,0); }
    // $18eb8 initializes these pointers; the first project list entry
    // is the unchanged source word at $11e12.
    static void source_production_selection(AtariReloadRam& ram) {
        ram.longword(0x11d1e,0x11dc6);
        ram.longword(0x11d16,0x11d84);
        assert(ram.word(0x11e12)==2);
        std::fill_n(ram.owned_.begin()+0x11e12,2,1);
    }
    static void source_production_name(AtariReloadRam& ram) { ram.bytes_[0x117c3]=0xa6; }
    // State left by the verified first Production-to-bay transfer.
    static void source_occupied_bay(AtariReloadRam& ram) {
        ram.word_at(0x11e0a,1); ram.word_at(0x11dc6,0);
        ram.longword(0x11d1e,0x11dc6);
        ram.word_at(0x117c8,3);
        const std::array<std::uint8_t,1> flags{0x41}, status{4}, clear{0};
        ram.store(0x117c2,flags); ram.store(0x117c5,status); ram.store(0x11d48,clear);
    }
    static std::string screen_region(const AtariReloadRam& ram) {
        std::vector<std::uint8_t> region;
        for(unsigned row=156;row<164;++row) {
            const auto part=ram.read(0x71100+row*160+120,40);
            assert(part);
            region.insert(region.end(),part->begin(),part->end());
        }
        return to_hex(sha256(region));
    }
    static void cold_production_stock(AtariReloadRam& ram) {
        std::fill_n(ram.bytes_.begin()+0x11d86,32,0);
    }
    static void source_mouse_timer(AtariReloadRam& ram) { ram.word_at(0x17fd0,50); }
    // Match the source CPU fixture's initial RNG seed and clock.
    static void source_world_clock(AtariReloadRam& ram) {
        ram.word_at(0x17064,0); ram.longword(0x18850,0); ram.word_at(0x1888e,0);
    }
    static std::string hash(const AtariReloadRam& ram,unsigned start,unsigned end) {
        return to_hex(sha256(std::span(ram.bytes_).subspan(start,end-start)));
    }
    static bool sidebar_fixture(AtariReloadRam& ram) {
        ram.startup_foreground_text_projected_=true;
        // The text service normally admits these during the foreground prelude.
        for (const auto [address,size]:std::array<std::pair<unsigned,unsigned>,4>{{
            {0x17b18,0x18},{0x17968,0xec},{0x17a68,0x44},{0x17df2,0x18}}})
            std::fill_n(ram.owned_.begin()+address,size,1);
        std::fill_n(ram.owned_.begin()+0x144cc,0x200,1);
        ram.word_at(0x17fc2,0); ram.word_at(0x17fc8,16); ram.word_at(0x17fce,0);
        ram.longword(0x1a3f6,0); ram.longword(0x1a416,0);
        const std::array<std::uint8_t,1> zero{0};
        ram.store(0x1a422,zero); ram.store(0x298a6,zero); ram.store(0x29f94,zero);
        ram.word_at(0x2a49a,3); ram.longword(0xb01a,0xb008);
        ram.word_at(0x298a8,0xffff); ram.longword(0x29f12,0x2a866);
        return AtariStartupMapToCursorProjection::project_foreground_idle_services(ram);
    }
    static bool sidebar_return(AtariReloadRam& ram) {
        ram.startup_foreground_services_projected_=false;
        ram.word_at(0x17fc2,320); ram.word_at(0x17fc8,96);
        return AtariStartupMapToCursorProjection::project_foreground_idle_services(ram);
    }
    // Test-only source fixture at the prelude screen boundary.
    static bool move_prelude_cursor(AtariReloadRam& ram) {
        ram.startup_resource_1e_projected_=true;
        ram.longword(0x2c056,0x71100);
        ram.longword(0x17fd6,0x18502);
        const std::array<std::uint8_t,2> initial{0,1};
        ram.store(0x17fd3,initial);
        AtariStartupCursorState cursor{320,96,0x18502,0,1};
        if (!AtariStartupCursorProjection::project(ram,cursor)) return false;
        const std::array<std::uint8_t,2> flags{cursor.drawn,cursor.enabled};
        ram.store(0x17fd3,flags);
        return AtariStartupCursorProjection::project_move(ram,400,7);
    }
    static std::string cursor_background(const AtariReloadRam& ram) {
        std::array<std::uint8_t,256> bytes{};
        for(unsigned row=0;row<16;++row)
            std::copy_n(ram.bytes_.begin()+0x748f0+row*160,16,bytes.begin()+row*16);
        return to_hex(sha256(bytes));
    }
};
}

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
        assert(!eon::AtariStartupCursorEnableProjection::before_vbl(*ram));
        assert(eon::AtariStartupFirstTextProjection::project_prelude(*ram,*machine));
        const auto prelude_screen=ram->read(0x71100,32000);
        assert(prelude_screen);
        constexpr const char* prelude_hashes[]={
            "aec8fd9c397d12424be7e1ca2a909d290544b0e2a7388f76c7aa664553139e1b",
            "9f251c566cd52af577df2536b6ccea295f84059856ec2ce82dbc550c22f4f30c",
            "ae98542021a64822b71f4dc780fa5d0d18789a5947ec056c3d734f6c3c39696f"};
        assert(eon::to_hex(eon::sha256(*prelude_screen))==prelude_hashes[selection-1]);
        auto sidebar_case=*ram;
        assert(eon::AtariStartupTestClock::sidebar_fixture(sidebar_case));
        constexpr const char* sidebar_hashes[]={
            "fda59fff1b66e65c59af3ecb346b585bd42b7e3eedc99448dc43e6cc75266234",
            "ba0d7b5cef6b085efd686f72b3b827c90b6718301e9ab91d16dd833d60cab25e",
            "bd6abcaea27453620260503797c6be1ee447a1c517f387a749c367d559e57dd1"};
        auto sidebar_screen=sidebar_case.read(0x71100,32000);
        assert(sidebar_screen && eon::to_hex(eon::sha256(*sidebar_screen))==sidebar_hashes[selection-1]);
        assert(eon::AtariStartupTestClock::sidebar_return(sidebar_case));
        sidebar_screen=sidebar_case.read(0x71100,32000);
        assert(sidebar_screen && eon::to_hex(eon::sha256(*sidebar_screen))==prelude_hashes[selection-1]);

        auto source_cursor_case=*ram;
        assert(eon::AtariStartupTestClock::move_prelude_cursor(source_cursor_case));
        constexpr const char* moved_hashes[]={
            "6b882e21e7d6b0c9160133eadd92d656a429ac77a20c871d4f402d5a90c2a1ce",
            "8d3f151ea18383a684cbe1b5a9b2c909dac714b4f0918a34fcd70be6850c234a",
            "b3507f0b1b8a59d7c49639a46d06ca73a2395a00fcdace2145b0427586a1f800"};
        const auto moved_screen=source_cursor_case.read(0x71100,32000);
        assert(moved_screen && eon::to_hex(eon::sha256(*moved_screen))==moved_hashes[selection-1]);
        constexpr const char* edge_hashes[][2]={
            {"7330689671daf09f352a7d7473cb752c6054c50815d9b5936816f3e8b4d61d8b",
             "64fc0d3e19277176a5edaeeb36eba196e2f9bc4238440aa5216b94bb6e535930"},
            {"ff7100b07271b4369b452a6c759df1849f35e8f41543b7a02e104832025bb396",
             "ea19402956e7619f1d20949a0ce4fe6b6053031be4ddff33202cff0f242b4f36"},
            {"eedfb25f7d9cee3389b88b15f6ace3aedc6e73845678e6929b4afa7f628294fc",
             "37737df97bc17a7d15196e998709d748d063062e0519f13b859dead213438e18"}};
        assert(eon::AtariStartupCursorProjection::project_move(source_cursor_case,638,190));
        auto edge=source_cursor_case.read(0x71100,32000);
        assert(edge && eon::to_hex(eon::sha256(*edge))==edge_hashes[selection-1][0]);
        assert(eon::AtariStartupCursorProjection::project_move(source_cursor_case,0,7));
        edge=source_cursor_case.read(0x71100,32000);
        assert(edge && eon::to_hex(eon::sha256(*edge))==edge_hashes[selection-1][1]);



        const auto cursor_flags=ram->read(0x17fd3,2);
        assert(cursor_flags && (*cursor_flags)[0]==0 && (*cursor_flags)[1]==1);
        assert(!eon::AtariStartupCursorEnableProjection::project(*ram));
        assert(!eon::AtariStartupCursorEnableProjection::before_vbl(*ram));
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
        const auto pre_vbl=eon::AtariStartupCursorEnableProjection::before_vbl(*ram);
        assert(pre_vbl && pre_vbl->stop_before_address==0x171d0 && pre_vbl->d0==0);
        auto live=*ram;
        assert(!eon::AtariReloadVblInitialServices::deliver(live));
        assert(!eon::AtariReloadVblNextServices::project(live));
        assert(!eon::AtariStartupVblSoundProjection::project(live));
        const auto live_text=eon::AtariStartupFirstTextProjection::project_string_pass(live);
        assert(live_text && live_text->stop_before==0x18fc6);
        const auto interrupt=eon::AtariReloadVblInitialServices::deliver(live);
        assert(interrupt && interrupt->prefix.next_pc==0x188f4
            && interrupt->stop_before_address==0x18952 && interrupt->prefix.d1_low==0x0504);
        const auto live_clock=live.read(0x18850,4), live_counter=live.read(0x18886,1);
        assert(live_clock && longword(*live_clock)==4 && live_counter && (*live_counter)[0]==1);
        assert(!eon::AtariReloadVblInitialServices::deliver(live));
        const auto timer=eon::AtariReloadVblNextServices::project(live);
        assert(timer && timer->stop_before_address==0x18a26 && timer->timer_write_count==12);
        const auto elapsed=live.read(0x18848,2), limit=live.read(0x1884a,2);
        const auto time=live.read(0x170f6,4), sub=live.read(0xb788,2), last=live.read(0x18844,4);
        assert(elapsed && (*elapsed)[0]==0 && (*elapsed)[1]==4);
        assert(limit && (*limit)[0]==0xf6 && (*limit)[1]==0x90);
        assert(time && longword(*time)==4 && sub && (*sub)[0]==0 && (*sub)[1]==4);
        assert(last && longword(*last)==0x1234567c);
        assert(!eon::AtariReloadVblNextServices::project(live));
        const auto sound=eon::AtariStartupVblSoundProjection::project(live);
        assert(sound && sound->stop_before_address==0x18a2c && sound->writes.size()==7);
        constexpr unsigned registers[]={0,1,8,4,5,10,7};
        constexpr unsigned values[]={0,0,0,0xf5,1,15,0xf8};
        // Independent source CPU trace at the PSG bus writes.
        for(unsigned i=0;i<7;++i) {
            assert(sound->writes[i].register_number==registers[i]);
            assert(sound->writes[i].value==values[i]);
        }
        const auto sound_clock=live.read(0x298ae,4), sound_delta=live.read(0x298ac,2);
        const auto voices=live.read(0x298c2,8);
        assert(sound_clock && longword(*sound_clock)==0x12345678);
        assert(sound_delta && (*sound_delta)[0]==0 && (*sound_delta)[1]==0);
        assert(voices && longword(voices->first(4))==0x29b52
            && longword(voices->subspan(4,4))==0x29bf2);
        for(const auto [destination,source]:std::array<std::pair<unsigned,unsigned>,2>{
                {{0x29b52,0x2b11c},{0x29bf2,0x2b13e}}}) {
            const auto copied=live.read(destination,34), original=live.read(source,34);
            assert(copied && original && std::equal(copied->begin(),copied->end(),original->begin()));
        }
        assert(!eon::AtariStartupVblSoundProjection::project(live));
        assert(!eon::AtariStartupFirstTextProjection::project_compressed_pass(live));
        assert(eon::AtariStartupVblReturnProjection::project(live)==0x18fc6);
        const auto blink=live.read(0x17fce,4);
        assert(blink && (*blink)[0]==0 && (*blink)[1]==0
            && (*blink)[2]==0 && (*blink)[3]==0x19);
        assert(!eon::AtariStartupVblReturnProjection::project(live));
        assert(eon::AtariStartupFirstTextProjection::project_compressed_pass(live));
        auto continued=live;
        assert(eon::AtariStartupScoreProjection::prepare(continued));
        assert(eon::AtariStartupSpriteDrawProjection::project(continued));
        assert(eon::AtariStartupScoreProjection::project(continued));
        assert(eon::AtariStartupSpriteDrawProjection::project_repeat(continued));
        const auto continued_palette=eon::AtariStartupPaletteProjection::project(continued);
        assert(continued_palette);
        eon::AtariStartupSetpaletteService continued_service;
        std::array<std::uint16_t,16> continued_colors{};
        assert(continued_service.request(continued,*continued_palette));
        assert(continued_service.on_vbl(continued,continued_colors));
        assert(eon::AtariStartupResource1eProjection::project(continued));
        assert(eon::AtariStartupSoundPrefixProjection::project(continued));
        for (const auto input:{0U,0x36U,0x37U})
            assert(eon::AtariStartupSoundDispatchProjection::project_next(continued,input));
        assert(eon::AtariStartupSoundDispatchProjection::project_counter(continued));
        auto split=*ram;
        assert(!eon::AtariStartupFirstTextProjection::project_compressed_pass(split));
        const auto first=eon::AtariStartupFirstTextProjection::project_string_pass(split);
        assert(first && first->stop_before==0x18fc6 && first->compressed_writes.empty());
        assert(footprint(first->string_writes)==
            "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1");
        assert(!eon::AtariStartupFirstTextProjection::project_string_pass(split));
        // An interrupt may arrive at this foreground boundary. Its prefix
        // must not authorize the next foreground service before return.
        auto interrupted=split;
        const auto irq=eon::AtariReloadVblPrefix::deliver(interrupted);
        assert(irq && irq->next_pc==0x188f4);
        assert(!eon::AtariStartupFirstTextProjection::project_compressed_pass(interrupted));
        const auto second=eon::AtariStartupFirstTextProjection::project_compressed_pass(split);
        assert(second && footprint(*second)==
            "e00d624f621d3f6d0d0080dffc361e3ae34cdf224981e7509ba9aab1d2b29daa");
        assert(!eon::AtariStartupFirstTextProjection::project_compressed_pass(split));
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
        assert(!eon::AtariStartupClockSeedProjection::project(*ram));
        assert(eon::AtariStartupPostResourcePrefixProjection::project(*ram));
        {
            auto production=*ram;
            auto invalid=production;
            eon::AtariStartupTestClock::invalidate_planet(invalid);
            assert(!eon::AtariStartupProductionGraphicsProjection::project_prefix(invalid));
            const auto graphics=eon::AtariStartupProductionGraphicsProjection::project_prefix(production);
            assert(graphics && graphics->stop_before_address==0x1cdd2 && graphics->written_bytes==24696);
            std::vector<eon::AtariStartupTextByteWrite> pixels;
            std::vector<std::uint32_t> addresses;
            for(unsigned row=0;row<168;++row)
                for(unsigned col=0;col<128;++col)
                    addresses.push_back(0x71100+16*160+3*8+row*160+col);
            for(unsigned plane=0;plane<4;++plane)
                for(unsigned row=0;row<133;++row)
                    for(unsigned col=0;col<3;++col)
                        for(unsigned byte=0;byte<2;++byte)
                            addresses.push_back(0x71100+16*160+17*8+plane*2+row*160+col*8+byte);
            std::sort(addresses.begin(),addresses.end());
            addresses.erase(std::unique(addresses.begin(),addresses.end()),addresses.end());
            for(const auto address:addresses) {
                const auto value=production.read(address,1);
                assert(value);
                pixels.push_back({address,(*value)[0]});
            }
            assert(pixels.size()==22568 && footprint(pixels)==
                "a72cc91737311236f4a95116421fc21bd8ef9f615a5c6ea0b9cb24b88ac2ac4e");
            assert(eon::AtariStartupProductionGraphicsProjection::project_initial_sprite(production));
            assert(eon::AtariStartupProductionGraphicsProjection::project_next_resource(production));
            for(unsigned row=0;row<29;++row)
                for(unsigned col=0;col<64;++col)
                    addresses.push_back(0x71100+153*160+12*8+row*160+col);
            std::sort(addresses.begin(),addresses.end());
            addresses.erase(std::unique(addresses.begin(),addresses.end()),addresses.end());
            pixels.clear();
            for(const auto address:addresses) {
                const auto value=production.read(address,1);
                assert(value);
                pixels.push_back({address,(*value)[0]});
            }
            assert(pixels.size()==22800 && footprint(pixels)==
                "063dd22bd31590c4263204353c9f17daec8f4cf5a05e86e72933ea3a5bd74f0d");
            assert(eon::AtariStartupProductionGraphicsProjection::project_remaining_resources(production));
            for(unsigned row=0;row<29;++row)
                for(unsigned col=0;col<64;++col)
                    addresses.push_back(0x71100+153*160+12*8+row*160+col);
            for(unsigned plane=0;plane<4;++plane) {
                for(unsigned row=0;row<46;++row)
                    for(unsigned col=0;col<3;++col)
                        for(unsigned byte=0;byte<2;++byte)
                            addresses.push_back(0x69400+plane*2+row*224+col*8+byte);
                for(unsigned row=0;row<48;++row)
                    for(unsigned col=0;col<4;++col)
                        for(unsigned byte=0;byte<2;++byte)
                            addresses.push_back(0x71100+44*160+4*8+plane*2+row*160+col*8+byte);
            }
            std::sort(addresses.begin(),addresses.end());
            addresses.erase(std::unique(addresses.begin(),addresses.end()),addresses.end());
            pixels.clear();
            for(const auto address:addresses) {
                const auto value=production.read(address,1);
                assert(value);
                pixels.push_back({address,(*value)[0]});
            }
            assert(pixels.size()==23904 && footprint(pixels)==
                "e0cae391523c36e4bab57d001cea2d60d5b02ebea80de930f140d00744ebe426");
            const auto text=eon::AtariStartupProductionGraphicsProjection::project_empty_text(production);
            constexpr const char* text_hashes[]={
                "b8eac8496961f306b9477a9ace3613cf190b08fa77313f19f66ba3223be6d3fc",
                "d54c045b04139d43f4dcce237f276af0e08eca88683f40fbf13757beed7bea48",
                "bc582d723aeb705c06a68559a2ff1f48cf4fd7506cc692f4740f409de60983ef"};
            constexpr const char* text_ids[]={
                "deuteros.atari.production.none-en","deuteros.atari.production.none-fr",
                "deuteros.atari.production.none-de"};
            assert(text && text->x==248 && text->y==156 && text->height==8
                && text->width==(selection==1 ? 64 : 40) && text->label_id==std::string_view(text_ids[selection-1])
                && text->writes.size()==(selection==1 ? 608 : 512)
                && footprint(text->writes)==text_hashes[selection-1]);
        }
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
        for(const auto clock:{0U,4U,12U,0xfffffffcU}) {
            auto candidate=*ram;
            eon::AtariStartupTestClock::set(candidate,clock);
            const auto seeded=eon::AtariStartupClockSeedProjection::project(candidate);
            assert(seeded && seeded->stop_before_address==0x26466 && seeded->lowmem_25e4==0
                && seeded->game_clock_18850==clock && seeded->seed==0);
            const auto seed=candidate.read(0x17064,2), clock_bytes=candidate.read(0x18850,4);
            assert(seed && (*seed)[0]==0 && (*seed)[1]==0 && clock_bytes && longword(*clock_bytes)==clock);
            assert(!eon::AtariStartupClockSeedProjection::project(candidate));
            auto wired=candidate;
            const auto mapped=eon::AtariStartupClockMapProjection::project_map(wired);
            if(clock==12) {
                assert(mapped && mapped->stop_before_address==0x17224);
                assert(!eon::AtariStartupClockMapProjection::project_map(wired));
            } else if(clock==4) {
                assert(mapped && mapped->stop_before_address==0x17224);
                const auto foreground=eon::AtariStartupMapToCursorProjection::project_foreground_text(wired);
                assert(foreground && !foreground->writes.empty());
                assert(!eon::AtariStartupMapToCursorProjection::project_foreground_text(wired));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_services(wired));
                assert(!eon::AtariStartupMapToCursorProjection::project_foreground_idle_services(wired));
                assert(!eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(wired,false));
                auto key_case=wired;
                const auto normal=eon::AtariStartupMapToCursorProjection::project_foreground_console_key(key_case,'c',false);
                assert(normal && !*normal);
                const auto normal_flag=key_case.read(0x13f36,2);
                assert(normal_flag && (*normal_flag)[0]==0 && (*normal_flag)[1]==0);
                auto pause_case=wired;
                const auto pause=eon::AtariStartupMapToCursorProjection::project_foreground_console_key(pause_case,'C',false);
                assert(pause && *pause);
                const auto pause_flag=pause_case.read(0x13f36,2);
                assert(pause_flag && (*pause_flag)[0]==1 && (*pause_flag)[1]==1);
                const auto still_paused=eon::AtariStartupMapToCursorProjection::project_foreground_console_key(pause_case,'c',true);
                assert(still_paused && *still_paused);
                const auto resume=eon::AtariStartupMapToCursorProjection::project_foreground_console_key(pause_case,'C',true);
                assert(resume && !*resume);
                assert(!eon::AtariStartupMapToCursorProjection::project_foreground_console_key(pause_case,'C',false));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(wired,true));
                if (selection==1) {
                    auto ui=wired;
                    assert(eon::AtariStartupCursorProjection::project_move(ui,20,144));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(ui));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(ui,true));
                    assert(eon::AtariStartupSidebarModalProjection::open_training(ui));
                    {
                        auto switch_panel=ui;
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(switch_panel,false));
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(switch_panel,true));
                        assert(eon::AtariStartupCursorProjection::project_move(switch_panel,20,160));
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(switch_panel));
                        const auto teams_action=switch_panel.read(0x1a3f6,4);
                        assert(teams_action && longword(*teams_action)==18);
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(switch_panel,true));
                        assert(eon::AtariStartupSidebarModalProjection::open_teams(switch_panel));
                        const auto teams_panel=switch_panel.read(0x1aea6,2);
                        assert(teams_panel && (*teams_panel)[1]==6);
                    }
                    std::vector<std::uint8_t> panel_pixels;
                    for (unsigned y=16;y<91;++y) {
                        const auto row=ui.read(0x71100+y*160+24,136);
                        assert(row);
                        panel_pixels.insert(panel_pixels.end(),row->begin(),row->end());
                    }
                    assert(eon::to_hex(eon::sha256(panel_pixels))==
                        "8c8c2819003d6ed103ec13af87da988aa2292cb4210aebf70dbbde1fd192aa77");
                    {
                        auto hover=ui;
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(hover,false));
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(hover,true));
                        assert(eon::AtariStartupCursorProjection::project_move(hover,420,128));
                        assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(hover));
                    }
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(ui,true));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(ui,false));
                    assert(eon::AtariStartupCursorProjection::project_move(ui,20,16));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(ui));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(ui,true));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(ui,true));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_clock_tick(ui));
                    assert(eon::AtariStartupSidebarModalProjection::enter(ui));
                    eon::AtariStartupTestClock::source_world_clock(ui);
                    for (unsigned step=1;step<=4;++step) {
                        for (unsigned vbl=0;vbl<15;++vbl)
                            assert(eon::AtariStartupSidebarModalProjection::timer_tick(ui));
                        const bool ok=step==1 ? eon::AtariStartupSidebarModalProjection::service_first_time_step(ui)
                            : step==2 ? eon::AtariStartupSidebarModalProjection::service_second_time_step(ui)
                            : step==3 ? eon::AtariStartupSidebarModalProjection::service_third_time_step(ui)
                            : eon::AtariStartupSidebarModalProjection::service_fourth_time_step(ui);
                        assert(ok);
                    }
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(ui,false));
                    assert(eon::AtariStartupSidebarModalProjection::release(ui));
                    assert(eon::AtariStartupSidebarModalProjection::position(ui,400,96));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(ui,true));
                    assert(eon::AtariStartupSidebarModalProjection::next_press(ui));
                    assert(eon::AtariStartupSidebarModalProjection::confirm_prefix(ui));
                    eon::AtariStartupTestClock::source_mouse_timer(ui);
                    assert(eon::AtariStartupSidebarModalProjection::stationary_mouse(ui));
                    assert(eon::AtariStartupSidebarModalProjection::earth_status(ui));
                    assert(eon::AtariStartupSidebarModalProjection::release_earth_status(ui));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(ui,true));
                    assert(eon::AtariStartupCursorProjection::project_move(ui,420,128));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(ui));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(ui,true));
                    assert(eon::AtariStartupSidebarModalProjection::click_training_recruit(ui));
                }
                auto modal=wired;
                assert(eon::AtariStartupCursorProjection::project_move(modal,0,16));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(modal));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(modal,true));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(modal,true));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_clock_tick(modal));
                assert(eon::AtariStartupSidebarModalProjection::enter(modal));
                assert(!eon::AtariStartupSidebarModalProjection::enter(modal));
                if (selection==1) {
                    auto panel=modal;
                    assert(eon::AtariStartupProductionGraphicsProjection::project_training_panel(panel));
                    // Exercise the bounded first Production allocation against
                    // the separately verified $1c4aa/$1aff8 source path.
                    auto training=modal;
                    eon::AtariStartupTestClock::source_world_clock(training);
                    for (unsigned step=1;step<=4;++step) {
                        for (unsigned vbl=0;vbl<15;++vbl)
                            assert(eon::AtariStartupSidebarModalProjection::timer_tick(training));
                        const bool ok=step==1 ? eon::AtariStartupSidebarModalProjection::service_first_time_step(training)
                            : step==2 ? eon::AtariStartupSidebarModalProjection::service_second_time_step(training)
                            : step==3 ? eon::AtariStartupSidebarModalProjection::service_third_time_step(training)
                            : eon::AtariStartupSidebarModalProjection::service_fourth_time_step(training);
                        assert(ok);
                    }
                    assert(eon::AtariStartupSidebarModalProjection::allocate_first_production_team(training));
                    auto staffed=training;
                    for (unsigned person=1;person<100;++person)
                        assert(eon::AtariStartupSidebarModalProjection::allocate_first_production_team(staffed));
                    const auto queued=staffed.read(0x11d5c,2);
                    assert(queued && (*queued)[0]==0 && (*queued)[1]==100);
                    assert(!eon::AtariStartupSidebarModalProjection::allocate_first_production_team(staffed));
                    for (unsigned step=1;step<=24;++step) {
                        for (unsigned vbl=0;vbl<15;++vbl)
                            assert(eon::AtariStartupSidebarModalProjection::timer_tick(training));
                        assert(eon::AtariStartupSidebarModalProjection::service_following_time_step(training));
                        const auto team=training.read(0x11dc6,2);
                        assert(team && (*team)[0]==0 && (*team)[1]==(step==24 ? 1 : 0));
                    }
                    const auto team=training.read(0x117c2,8);
                    assert(team && (*team)[0]==0x41 && (*team)[1]==9 && (*team)[3]==6);
                    eon::AtariStartupTestClock::source_production_selection(training);
                    const auto stock=eon::AtariStartupSidebarModalProjection::first_production_stock(training);
                    assert(stock && *stock);
                    auto empty_stock=training;
                    eon::AtariStartupTestClock::cold_production_stock(empty_stock);
                    const auto rejected=eon::AtariStartupSidebarModalProjection::first_production_stock(empty_stock);
                    assert(rejected && !*rejected);
                    auto occupied=training;
                    eon::AtariStartupTestClock::source_production_name(occupied);
                    assert(eon::AtariStartupProductionGraphicsProjection::project_prefix(occupied));
                    assert(eon::AtariStartupProductionGraphicsProjection::project_initial_sprite(occupied));
                    assert(eon::AtariStartupProductionGraphicsProjection::project_next_resource(occupied));
                    assert(eon::AtariStartupProductionGraphicsProjection::project_record_marker(occupied));
                    assert(eon::AtariStartupProductionGraphicsProjection::project_record_clear_and_panel(occupied));
                    assert(eon::AtariStartupProductionGraphicsProjection::project_default_panel(occupied));
                    const auto occupied_label=eon::AtariStartupProductionGraphicsProjection::project_occupied_label(occupied);
                    assert(occupied_label && occupied_label->x==232 && occupied_label->y==164);
                    assert(eon::AtariStartupTestClock::screen_region(occupied)==
                        "564c772b0c1ebc9c02e8dd321b43bb501648c907ffad276fbfd3870261883dfa");
                    for (unsigned step=0;step<8;++step) {
                        for (unsigned vbl=0;vbl<15;++vbl)
                            assert(eon::AtariStartupSidebarModalProjection::timer_tick(training));
                        assert(eon::AtariStartupSidebarModalProjection::service_following_time_step(training));
                    }
                    auto world=modal;
                    eon::AtariStartupTestClock::source_world_clock(world);
                    unsigned first_underflow=0;
                    for (unsigned step=1;step<=300;++step) {
                        const auto before=world.read(0x17064,2);
                        assert(before);
                        const auto old_seed=((*before)[0]<<8U)|(*before)[1];
                        for (unsigned vbl=0;vbl<15;++vbl)
                            assert(eon::AtariStartupSidebarModalProjection::timer_tick(world));
                        const bool serviced=step==1
                            ? eon::AtariStartupSidebarModalProjection::service_first_time_step(world)
                            : step==2 ? eon::AtariStartupSidebarModalProjection::service_second_time_step(world)
                            : step==3 ? eon::AtariStartupSidebarModalProjection::service_third_time_step(world)
                            : step==4 ? eon::AtariStartupSidebarModalProjection::service_fourth_time_step(world)
                            : eon::AtariStartupSidebarModalProjection::service_following_time_step(world);
                        assert(serviced);
                        const auto after=world.read(0x17064,2);
                        assert(after);
                        const auto new_seed=((*after)[0]<<8U)|(*after)[1];
                        if (step>2 && old_seed!=new_seed && !first_underflow) first_underflow=step;
                        if (first_underflow) assert(first_underflow>100);
                    }
                    const auto phase=world.read(0x13f30,1),event=world.read(0x1885e,1);
                    assert(first_underflow && phase && (*phase)[0]==45
                        && event && (*event)[0]==0);
                }
                std::vector<std::uint8_t> highlight;
                for(unsigned r=0;r<16;++r) for(unsigned col=0;col<3;++col)
                    for(unsigned plane=0;plane<4;++plane) {
                        const auto pixel=modal.read(0x71100+(64+r)*160+(col/2)*8+(col&1U)+plane*2,1);
                        assert(pixel); highlight.push_back((*pixel)[0]);
                    }
                assert(eon::to_hex(eon::sha256(highlight))==
                    "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967");
                assert(!eon::AtariStartupSidebarModalProjection::release(modal));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(modal,false));
                assert(eon::AtariStartupSidebarModalProjection::release(modal));
                assert(eon::AtariStartupSidebarModalProjection::position(modal,400,96));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(modal,true));
                assert(eon::AtariStartupSidebarModalProjection::next_press(modal));
                assert(eon::AtariStartupSidebarModalProjection::confirm_prefix(modal));
                const auto selection_state=modal.read(0x18888,2), cursor_state=modal.read(0x17fd3,2);
                assert(selection_state && (*selection_state)[0]==0 && (*selection_state)[1]==7
                    && cursor_state && (*cursor_state)[0]==1 && (*cursor_state)[1]==0);
                highlight.clear();
                for(unsigned r=0;r<16;++r) for(unsigned col=0;col<3;++col)
                    for(unsigned plane=0;plane<4;++plane) {
                        const auto pixel=modal.read(0x71100+(16+r)*160+(col/2)*8+(col&1U)+plane*2,1);
                        assert(pixel); highlight.push_back((*pixel)[0]);
                    }
                assert(eon::to_hex(eon::sha256(highlight))==
                    "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f");
                eon::AtariStartupTestClock::source_mouse_timer(modal);
                assert(eon::AtariStartupSidebarModalProjection::stationary_mouse(modal));
                const auto mouse_x=modal.read(0x17fc2,2),mouse_y=modal.read(0x17fc8,2);
                assert(mouse_x && (*mouse_x)[1]==74 && mouse_y && (*mouse_y)[1]==96);
                const auto status=eon::AtariStartupSidebarModalProjection::earth_status(modal);
                assert(status);
                std::vector<std::uint8_t> touched(32000);
                for (const auto& w:*status) {
                    assert(w.address>=0x71100 && w.address<0x78e00);
                    touched[w.address-0x71100]=1;
                }
                std::vector<std::uint8_t> final;
                for (unsigned i=0;i<touched.size();++i) if (touched[i]) {
                    const auto byte=modal.read(0x71100+i,1);
                    assert(byte); final.push_back((*byte)[0]);
                }
                constexpr const char* status_hashes[]={
                    "f48abf6268a03de0dca95102d2898ad50e6242f860b371692dbb27d0ac8d0451",
                    "ddda8b9afd127ea04e9cfa1ff7355b78401a88af4f314af958d0b91353f69b36",
                    "60c5fd5e8aa8c8add507eba23fc2db776d96c3e53913853b8379a7a0248a566c"};
                assert(final.size()==576 && eon::to_hex(eon::sha256(final))==status_hashes[selection-1]);
                assert(eon::AtariStartupSidebarModalProjection::release_earth_status(modal));
                assert(!eon::AtariStartupSidebarModalProjection::release_earth_status(modal));
                final.clear();
                for(unsigned row=4;row<12;++row) for(unsigned col=0;col<120;++col) {
                        const auto byte=modal.read(0x71100+row*160+col,1);
                        assert(byte); final.push_back((*byte)[0]);
                }
                assert(final.size()==960 && eon::to_hex(eon::sha256(final))==
                    "3dc463a76fc170607c07b104c3cb531362ce7d6e10c1a34e0c0f370aeae08ce8");
                assert(!eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(wired,true));
                auto moved=wired;
                const auto old_save=moved.read(0x183f8,256);
                assert(old_save);
                const std::vector<std::uint8_t> saved(old_save->begin(),old_save->end());
                assert(!eon::AtariStartupCursorProjection::project_move(moved,640,7));
                assert(eon::AtariStartupCursorProjection::project_move(moved,400,7));
                const auto new_save=moved.read(0x183f8,256), destination=moved.read(0x18604,4);
                assert(new_save && destination);
                assert(new_save->size()==256);
                assert(longword(*destination)==0x71160);
                for(unsigned row=0;row<16;++row) {
                    const auto restored=moved.read(0x748f0+row*160,16);
                    assert(restored && std::equal(restored->begin(),restored->end(),saved.begin()+row*16));
                }
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(moved));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(moved,true));
                const auto mx=moved.read(0x170fa,2), mt=moved.read(0x170f6,4);
                assert(mx && (*mx)[0]==1 && (*mx)[1]==144 && mt && longword(*mt)==0);
                auto sidebar=wired;
                assert(eon::AtariStartupCursorProjection::project_move(sidebar,34,32));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(sidebar,true));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(sidebar));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(sidebar,true));
                const auto press_x=sidebar.read(0x1a41e,2), press_y=sidebar.read(0x1a420,2);
                const auto hover=sidebar.read(0x1a404,2), hover_action=sidebar.read(0x1a402,2);
                assert(press_x && (*press_x)[1]==49 && press_y && (*press_y)[1]==32);
                assert(hover && (*hover)[1]==3 && hover_action && (*hover_action)[1]==0);
                for (const auto [x,y,index]:std::array<std::array<unsigned,3>,5>{{
                        {74,96,1},{0,120,4},{34,120,5},{0,184,12},{74,184,13}}}) {
                    auto inactive=wired;
                    assert(eon::AtariStartupMapToCursorProjection::foreground_position_supported(x,y));
                    assert(eon::AtariStartupCursorProjection::project_move(inactive,x,y));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(inactive));
                    const auto selected=inactive.read(0x1a404,2), action=inactive.read(0x1a3f6,4);
                    assert(selected && ((*selected)[0]*256U+(*selected)[1])==index);
                    assert(action && (*action)[0]==0 && (*action)[1]==0 && (*action)[2]==0 && (*action)[3]==0);
                }
                assert(!eon::AtariStartupMapToCursorProjection::inactive_right_sidebar(0,96));
                auto teams=wired;
                assert(eon::AtariStartupCursorProjection::project_move(teams,0,160));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(teams,true));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(teams));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(teams,true));
                assert(eon::AtariStartupSidebarModalProjection::open_teams(teams));
                {
                    auto advance_from_teams=teams;
                    assert(eon::AtariStartupSidebarModalProjection::move_teams_cursor(advance_from_teams,0,16));
                    const auto action=advance_from_teams.read(0x1a3f6,4);
                    const auto mode=advance_from_teams.read(0x2a498,2);
                    assert(action && longword(*action)==26 && mode && (*mode)[1]==4);
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(advance_from_teams,true));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_clock_tick(advance_from_teams));
                    assert(eon::AtariStartupSidebarModalProjection::enter(advance_from_teams));
                }
                {
                    auto occupied_bay=teams;
                    eon::AtariStartupTestClock::source_occupied_bay(occupied_bay);
                    assert(eon::AtariStartupSidebarModalProjection::move_teams_cursor(occupied_bay,145,60));
                    const auto action=occupied_bay.read(0x1a3f6,4);
                    assert(action && longword(*action)==174);
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(occupied_bay,true));
                    assert(eon::AtariStartupSidebarModalProjection::click_first_bay(occupied_bay));
                    const auto queue=occupied_bay.read(0x11dc6,2), bay=occupied_bay.read(0x11e0a,2);
                    const auto assignment=occupied_bay.read(0x117c8,2);
                    assert(queue && (*queue)[1]==1 && bay && (*bay)[1]==0
                        && assignment && (*assignment)[1]==3);
                }
                for (const unsigned status:{4U,5U}) {
                    const auto returned=eon::AtariStartupSidebarModalProjection::project_first_bay_return(
                        {0,1,3,0x41,static_cast<std::uint8_t>(status),0});
                    assert(returned && returned->queue==1 && returned->bay==0 && returned->assignment==3);
                }
                auto probe=teams;
                assert(eon::AtariStartupCursorProjection::project_move(probe,0,120));
                assert(teams.read(0x1a416,4) && longword(*teams.read(0x1a416,4))==0x197f6);
                assert(teams.read(0x1aea6,2) && (*teams.read(0x1aea6,2))[1]==6);
                assert(teams.read(0x11d2c,4) && longword(*teams.read(0x11d2c,4))==0x11e0a);
                assert(eon::AtariStartupSidebarModalProjection::move_teams_cursor(teams,0,120));
                const auto teams_hover=teams.read(0x1a404,2), teams_action=teams.read(0x1a3f6,4);
                assert(teams_hover && (*teams_hover)[1]==4 && teams_action && longword(*teams_action)==0);
                for (unsigned row=0;row<4;++row) for (unsigned y:{60U+28U*row, std::min(166U,87U+28U*row)}) {
                    assert(eon::AtariStartupSidebarModalProjection::move_teams_cursor(teams,145,y));
                    const auto selected=teams.read(0x1a404,2), action=teams.read(0x1a3f6,4);
                    assert(selected && (*selected)[1]==row+1 && action && longword(*action)==129);
                }
                auto training_from_teams=teams;
                assert(eon::AtariStartupSidebarModalProjection::move_teams_cursor(training_from_teams,0,144));
                const auto training_action=training_from_teams.read(0x1a3f6,4);
                assert(training_action && longword(*training_action)==15);
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(training_from_teams,true));
                assert(eon::AtariStartupSidebarModalProjection::open_training(training_from_teams));
                const auto training_panel=training_from_teams.read(0x1aea6,2);
                assert(training_panel && (*training_panel)[1]==1);
                for (const auto [y,action,index]:std::array<std::array<unsigned,3>,6>{{
                        {136,15,15},{143,15,15},{151,15,15},
                        {152,18,17},{160,18,17},{167,18,17}}}) {
                    auto row=wired;
                    assert(eon::AtariStartupMapToCursorProjection::foreground_position_supported(0,y));
                    assert(eon::AtariStartupCursorProjection::project_move(row,0,y));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(row));
                    const auto selected=row.read(0x1a3f6,4), text=row.read(0x1a402,2);
                    assert(selected && (*selected)[3]==action && text && (*text)[1]==index);
                }
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_left_state(sidebar,false));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(sidebar));
                assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(sidebar,true));
                assert(!eon::AtariStartupMapToCursorProjection::foreground_position_supported(0,79));
                assert(!eon::AtariStartupMapToCursorProjection::foreground_position_supported(113,186));
                assert(!eon::AtariStartupMapToCursorProjection::foreground_position_supported(638,191));
                auto repeated=wired;
                for (unsigned tick=1;tick<=3;++tick) {
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_repeat_services(repeated));
                    assert(eon::AtariStartupMapToCursorProjection::project_foreground_idle_poll(repeated,true));
                    const auto elapsed=repeated.read(0x170f6,4);
                    assert(elapsed && longword(*elapsed)==tick*4);
                }

                const auto x=wired.read(0x170fa,2), timer=wired.read(0x170f6,4);
                assert(x && (*x)[0]==1 && (*x)[1]==64 && timer && longword(*timer)==0);
                const auto cleared=wired.read(0x1a422,1);
                assert(cleared && (*cleared)[0]==0);
                // Independent source execution at the first delivered VBL.
                constexpr const char* boards[]={
                    "85907293d8168ebac8d4b06e52a129c982e603033c57afbbde05e4080319d4ca",
                    "633289734392118652c9630c2fabc027e90635481acb19b6165e3b7914ab447c",
                    "3a7a981085c0f30b7e272ceaf5383688bfae16584c4704a7378f6b71ddf32737"};
                constexpr const char* tiles[]={
                    "091abd3506b245e36d6c797fecff46484e9d570040e7b25a8912342915969bf9",
                    "4a895088a97c167c05f8de63eb5b6d8b5cb682268c5ef3d067ccabc7f076f060",
                    "6aea90fb5259f71e4a437b3d2855f179dff9169ba97aed0593f82e8a71c35eb0"};
                constexpr std::uint16_t seeds[]={0x7930,0xde1d,0x46be};
                assert(eon::AtariStartupTestClock::hash(wired,0x13f8c,0x14078)==boards[selection-1]);
                assert(eon::AtariStartupTestClock::hash(wired,0x140a2,0x14142)==tiles[selection-1]);
                const auto final_seed=wired.read(0x17064,2);
                assert(final_seed && ((unsigned((*final_seed)[0])<<8U)|(*final_seed)[1])==seeds[selection-1]);
            } else if(clock==0 || clock==0xfffffffcU) {
                // No fabricated clock or unowned RNG bytes on failure.
                assert(!mapped);
                assert(eon::AtariStartupPostResourcePrefixProjection::admit_map_rng_page(wired));
            }
            if(clock==12) {
                assert(!eon::AtariStartupMapToCursorProjection::project(candidate));
                assert(eon::AtariStartupPostResourcePrefixProjection::admit_map_rng_page(candidate));
                assert(eon::AtariStartupPostResourcePrefixProjection::admit_map_rng_ranges(candidate));
                const auto block=eon::AtariStartupFirstMapBlockProjection::project(candidate);
                assert(block);
                for(unsigned i=1;i<8;++i) {
                    const auto next=eon::AtariStartupMapContinuationProjection::project_next(candidate);
                    assert(next);
                }
                constexpr const char* boards[]={
                    "34e102680f2f7f9f922023705a20c624504ff869cbf234cd688c81a287b37893",
                    "662b5f8d6cb4411d3b6da0d6c67b962d16f5a0be9079391e0175255dbc3a748f",
                    "aab7dfc83ae4fd0e8287c694415ca0efb8885c7315ab6b6a3c7993aff170d130"};
                constexpr const char* tiles[]={
                    "ef3a615fd1c8deec46332c5959f109a7f2759b5c4f7c34b17ae65d05427b5f64",
                    "b37cdd32e916ebfeea1c2d75cecb6e67f6db8023d0cb2d4972a3d2fcb2bdc52b",
                    "58b350c1b914041cdb929a3ed20a3ea4d6bda75af6a5551f0231824c57c9b784"};
                assert(eon::AtariStartupTestClock::hash(candidate,0x13f8c,0x14078)==boards[selection-1]);
                assert(eon::AtariStartupTestClock::hash(candidate,0x140a2,0x14142)==tiles[selection-1]);
                assert(eon::AtariStartupTestClock::cursor_background(candidate)==
                    "190d9841fafede2748cac5bc4dd499595507ec76626d8ba21db4fdb73e5e4b1c");
                const auto cursor=eon::AtariStartupMapToCursorProjection::project(candidate);
                assert(cursor && cursor->stop_before_address==0x17224
                    && cursor->cursor.destination==0x748f0 && cursor->score==0x127a3980);
                assert(eon::AtariStartupTestClock::cursor_background(candidate)==
                    "118281c4677c242d39afed79567430270ade7cd8b1f25b09a98306bba8da5459");
                const auto saved=candidate.read(0x183f8,256), flags=candidate.read(0x17fd3,2);
                const auto score_copy=candidate.read(0x1426c,4);
                assert(saved && eon::to_hex(eon::sha256(*saved))==
                    "190d9841fafede2748cac5bc4dd499595507ec76626d8ba21db4fdb73e5e4b1c");
                assert(flags && (*flags)[0]==1 && (*flags)[1]==0 && score_copy
                    && longword(*score_copy)==0x127a3980);
                assert(!eon::AtariStartupMapToCursorProjection::project(candidate));
            }
        }
        for(auto& write:score) {
            const auto value=ram->read(write.address,1);
            assert(value);
            write.value=(*value)[0];
        }
        assert(footprint(score)=="22bd950fe45d7d830cf5fb7bdd1034921c0b7f35bf2db737fb3c2bd243c237f7");
    }
}
