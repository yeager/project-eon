#define EON_ATARI_RAM_TEST_CLOCK
#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_startup_entry.hpp"
#include "engine/deuteros_atari_startup_first_resource.hpp"
#include "engine/deuteros_atari_startup_second_resource.hpp"
#include "engine/deuteros_atari_startup_sprite_draw.hpp"
#include "engine/deuteros_atari_startup_palette.hpp"
#include "engine/deuteros_atari_startup_resource_1e.hpp"
#include "engine/deuteros_atari_startup_sound_prefix.hpp"
#include "engine/deuteros_atari_startup_sound_dispatch.hpp"
#include "engine/deuteros_atari_startup_cursor.hpp"
#include "engine/deuteros_atari_startup_map_prefix.hpp"
#include "engine/deuteros_atari_startup_random.hpp"
#include "engine/deuteros_atari_startup_first_map_block.hpp"
#include "engine/deuteros_atari_startup_post_resource_prefix.hpp"
#include "engine/deuteros_atari_startup_map_continuation.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

namespace eon {
class AtariStartupTestClock {
public:
    static void set(AtariReloadRam& ram, std::uint32_t clock) { ram.longword(0x18850,clock); }
};
}

int main(int argc, char** argv) {
    // Independent 68000 source-prefix oracle also exercises expiry and
    // byte underflow. These are synthetic inputs to the bounded arithmetic.
    constexpr auto normal = eon::AtariReloadVblPrefix::countdown(0x0505);
    constexpr auto expiry = eon::AtariReloadVblPrefix::countdown(0x0501);
    constexpr auto underflow = eon::AtariReloadVblPrefix::countdown(0);
    static_assert(normal.d1_low==0x0504 && !normal.expiry && !normal.x_flag);
    static_assert(expiry.d1_low==0x0505 && expiry.expiry && !expiry.x_flag);
    static_assert(underflow.d1_low==0x00ff && !underflow.expiry && underflow.x_flag);
    if (argc != 3 || !std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2])) return 77;
    const auto d1 = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    const auto d2 = eon::extract_verified_asset_by_sha256(argv[2],
        "7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d",
        "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193");
    assert(d1 && d2);
    const eon::AtariPostWaitExit exit{9,4,0x1000,1,0x1e00,0,0x80,0,{}};
    const auto reload = eon::reload_atari_post_wait_intro(*d1,exit,0xb000,0x71100);
    assert(reload);
    auto invalid = *reload;
    invalid.intro[0] ^= 1;
    assert(!eon::AtariReloadRam::from_cold_reload(*d1,invalid,0x800,0));
    assert(!eon::AtariReloadRam::from_cold_reload(*d1,*reload,0xb000,0));
    for (unsigned selection=1; selection<=3; ++selection) {
        auto ram = eon::AtariReloadRam::from_cold_reload(*d1,*reload,0x800,0x12345678);
        assert(ram && ram->generation()==9);
        assert(!ram->read(0x3000,1) && !ram->read(0x71100,1));
        assert(!ram->read(0xfffff,2) && !ram->read(UINT32_MAX,1));
        assert(!eon::AtariReloadVblPrefix::install_from_source(*ram));
        const auto machine = eon::AtariReloadMenuMachine::from_initial_loader(
            *d1,0xb000,0x71100,0,eon::AtariRamConfiguration::one_mebibyte());
        assert(machine);
        auto menu = eon::AtariReloadMenuContinuation::begin(*d1,*reload,*machine);
        assert(menu);
        menu->menu().poll();
        menu->menu().set_number_make(selection+1);
        menu->menu().poll();
        assert(menu->menu().selection()==selection && menu->begin_choice());
        assert(menu->select_disk2(*d2));
        assert(!menu->poll_disk_key(false));
        const auto load = menu->poll_disk_key(true);
        assert(load);
        auto corrupt = *load;
        corrupt.graphics_c8000[0] ^= 1;
        assert(!eon::AtariReloadMediaProjection::apply_menu(*ram,*d1,*d2,corrupt));
        assert(!ram->read(0xc8000,1));
        assert(!eon::AtariReloadMediaProjection::apply_graphics(*ram,*d2,*load));
        assert(eon::AtariReloadMediaProjection::apply_menu(*ram,*d1,*d2,*load));
        assert(!ram->read(0x13000,1) && !ram->read(0x25dc,4));
        assert(!eon::AtariReloadMediaProjection::apply_menu(*ram,*d1,*d2,*load));
        assert(eon::AtariReloadVblPrefix::install_from_source(*ram));
        assert(!eon::AtariReloadVblPrefix::deliver(*ram));
        auto wrong_selection = *load;
        wrong_selection.selection = selection == 1 ? 2 : 1;
        assert(!eon::AtariReloadMediaProjection::apply_graphics(*ram,*d2,wrong_selection));
        assert(eon::AtariReloadMediaProjection::apply_graphics(*ram,*d2,*load));
        assert(!eon::AtariReloadMediaProjection::apply_graphics(*ram,*d2,*load));
        const auto small_ram = eon::AtariRamConfiguration::from_register(0);
        assert(small_ram && !eon::AtariStartupEntryProjection::project(*ram,*small_ram));
        assert(!ram->read(0x25dc,4) && !ram->read(0x1e89a,4));
        const auto entry = eon::AtariStartupEntryProjection::project(
            *ram,eon::AtariRamConfiguration::one_mebibyte());
        assert(entry && entry->next_pc==0x171be && entry->d0==0xc004d && entry->d1==0x80000);
        const auto workspace = *ram->read(0x25dc,4);
        const auto destination = *ram->read(0x1e89a,4);
        assert(workspace[0]==0 && workspace[1]==0x0c && workspace[2]==0x80 && workspace[3]==0);
        assert(destination[0]==0 && destination[1]==8 && destination[2]==0 && destination[3]==0);
        assert(!eon::AtariStartupEntryProjection::project(
            *ram,eon::AtariRamConfiguration::one_mebibyte()));
        auto source_machine = *machine;
        source_machine.selection_25d8 = static_cast<std::uint16_t>(selection);
        source_machine.workspace_25dc = 0xc8000;
        auto wrong_machine = source_machine;
        wrong_machine.screen_25f4 = 0xb000;
        assert(!eon::AtariStartupSecondResourceProjection::project(*ram));
        assert(!eon::AtariStartupPaletteProjection::project(*ram));
        assert(!eon::AtariStartupResource1eProjection::project(*ram));
        assert(!eon::AtariStartupMapPrefixProjection::project(*ram));
        assert(!eon::AtariStartupRandomProjection::seed_from_source(*ram,0));
        assert(!eon::AtariStartupRandomProjection::prepare_table(*ram));
        eon::AtariStartupCursorState cursor{0x140,0x60,0x18502,0,1};
        assert(!eon::AtariStartupCursorProjection::project(*ram,cursor));
        assert(!eon::AtariStartupSpriteDrawProjection::project(*ram));
        assert(!eon::AtariStartupFirstResourceProjection::project(*ram,wrong_machine));
        assert(!ram->read(0x78418,2));
        const auto resource = eon::AtariStartupFirstResourceProjection::project(*ram,source_machine);
        assert(resource && resource->return_pc==0x171c4 && resource->source_address==0x63a74
            && resource->destination_address==0x78418 && resource->written_bytes==2176);
        assert(!eon::AtariStartupFirstResourceProjection::project(*ram,source_machine));
        assert(!ram->read(0x71100,1));
        std::vector<std::uint8_t> footprint;
        for (unsigned plane=0;plane<4;++plane)
            for (unsigned row=0;row<16;++row)
                for (unsigned col=0;col<17;++col) {
                    const auto word = ram->read(0x78418+plane*2+row*160+col*8,2);
                    assert(word);
                    footprint.insert(footprint.end(),word->begin(),word->end());
                }
        assert(eon::to_hex(eon::sha256(footprint)) ==
            "500c618cbe15f3b4e15461b77221cde4b924b4184b4ae5a229481286a5901dfe");
        const auto second_source = *ram->read(0x63c3e,0xe9);
        assert(!eon::AtariStartupPlanarRle::decode<640>(second_source.first(0xe8)));
        const auto second = eon::AtariStartupSecondResourceProjection::project(*ram);
        assert(second && second->return_pc==0x171ce && second->source_address==0x63c3e
            && second->destination_address==0x71178 && second->written_bytes==640);
        assert(!eon::AtariStartupSecondResourceProjection::project(*ram));
        footprint.clear();
        for (unsigned plane=0;plane<4;++plane)
            for (unsigned row=0;row<16;++row)
                for (unsigned col=0;col<5;++col) {
                    const auto word = ram->read(0x71178+plane*2+row*160+col*8,2);
                    assert(word);
                    footprint.insert(footprint.end(),word->begin(),word->end());
                }
        assert(eon::to_hex(eon::sha256(footprint)) ==
            "120fdce54035a9966e52a293aa19bb5160cede2dc7665ccf68d879b2ed095c51");
        assert(!ram->read(0x71100,1));
        const auto sprites = eon::AtariStartupSpriteDrawProjection::project(*ram);
        assert(sprites && sprites->stop_before_address==0x18d46
            && sprites->blits==8 && sprites->written_bytes==1536);
        assert(!eon::AtariStartupSpriteDrawProjection::project(*ram));
        std::vector<std::uint32_t> addresses;
        for (const auto start : {0x71b00U,0x71b09U,0x72500U,0x72509U,
                0x72f00U,0x72f09U,0x73900U,0x73909U})
            for (unsigned row=0;row<16;++row) {
                auto at=start+row*160;
                for (unsigned col=0;col<3;++col) {
                    for (unsigned plane=0;plane<4;++plane) addresses.push_back(at+plane*2);
                    ++at;
                    if (!(at & 1U)) at+=6;
                }
            }
        std::sort(addresses.begin(),addresses.end());
        assert(std::adjacent_find(addresses.begin(),addresses.end())==addresses.end());
        footprint.clear();
        for (const auto address:addresses) {
            const auto byte=ram->read(address,1);
            assert(byte);
            footprint.push_back((*byte)[0]);
        }
        assert(eon::to_hex(eon::sha256(footprint)) ==
            "45ba187fe0c6fc7239b7994aad486a1e667167ad44a94d40c6e36a64504037bf");
        const auto palette=eon::AtariStartupPaletteProjection::project(*ram);
        assert(palette && palette->trap_pc==0x2c120 && palette->source_pointer==0x1447a
            && palette->return_pc==0x2c122 && palette->selector==6);
        assert(eon::to_hex(eon::sha256(palette->source_bytes)) ==
            "2dc8f663059fdafb783e2b2a32514cf1ff973023491311cca3c6d1d4260f24e5");
        const auto palette_ram=ram->read(0x1447a,32);
        assert(palette_ram && std::equal(palette_ram->begin(),palette_ram->end(),
            palette->source_bytes.begin()));
        assert((*ram->read(0x18884,1))[0]==0);
        assert(!eon::AtariStartupPaletteProjection::project(*ram));
        eon::AtariStartupSetpaletteService setpalette;
        std::array<std::uint16_t,16> displayed{};
        displayed.fill(0x123);
        const auto old_display=displayed;
        assert(!eon::AtariStartupResource1eProjection::project(*ram));
        auto wrong_palette=*palette;
        wrong_palette.source_pointer+=2;
        assert(!setpalette.request(*ram,wrong_palette) && !setpalette.pending());
        assert(setpalette.request(*ram,*palette) && setpalette.pending());
        assert(!setpalette.request(*ram,*palette));
        assert(displayed==old_display);
        const auto resource_1e=eon::AtariStartupResource1eProjection::project(*ram);
        assert(resource_1e && resource_1e->return_pc==0x18e6e
            && resource_1e->source_address==0x422bc && resource_1e->destination_address==0x71b18
            && resource_1e->written_bytes==22848);
        assert(!eon::AtariStartupResource1eProjection::project(*ram));
        footprint.clear();
        for (unsigned row=0;row<168;++row)
            for (unsigned col=0;col<17;++col)
                for (unsigned plane=0;plane<4;++plane) {
                    const auto pair=ram->read(0x71b18+row*160+col*8+plane*2,2);
                    assert(pair);
                    footprint.insert(footprint.end(),pair->begin(),pair->end());
                }
        assert(eon::to_hex(eon::sha256(footprint)) ==
            "91ebc62bf26a7cf2e5fe86053db442963ffe972e95532d95bb08c2b0155265c9");
        assert(displayed==old_display);
        assert(setpalette.on_vbl(*ram,displayed) && !setpalette.pending());
        assert(!setpalette.on_vbl(*ram,displayed));
        for(unsigned i=0;i<16;++i)
            assert(displayed[i]==((palette->source_bytes[i*2]<<8U)|palette->source_bytes[i*2+1]));
        // The independent source trace reaches $29fe2 with D0=0 after
        // updating the table pointer, flag, and sound control fields.
        auto sound_ram=*ram;
        const auto sound=eon::AtariStartupSoundPrefixProjection::project(sound_ram);
        assert(sound && sound->stop_before==0x29fe2 && sound->return_pc==0x18e88 && sound->d0==0);
        assert(!eon::AtariStartupSoundPrefixProjection::project(sound_ram));
        const auto pointer=sound_ram.read(0x1a40e,4), flag=sound_ram.read(0x13e86,1);
        const auto word=sound_ram.read(0x2a49a,2), byte=sound_ram.read(0x298a6,1);
        assert(pointer && (*pointer)[0]==0 && (*pointer)[1]==1
            && (*pointer)[2]==0x8e && (*pointer)[3]==0xb8);
        assert(flag && (*flag)[0]==1 && word && (*word)[0]==0 && (*word)[1]==0);
        assert(byte && (*byte)[0]==0);
        const auto sound_hash=[&](std::uint32_t a,std::size_t n) {
            const auto bytes=sound_ram.read(a,n);
            assert(bytes);
            return eon::to_hex(eon::sha256(*bytes));
        };
        assert(!eon::AtariStartupSoundDispatchProjection::project_counter(sound_ram));
        assert(!eon::AtariStartupSoundDispatchProjection::project_next(sound_ram,0x36));
        const auto first_sound=eon::AtariStartupSoundDispatchProjection::project_next(sound_ram,0);
        assert(first_sound && first_sound->return_pc==0x18e88);
        assert(sound_hash(0x298a8,2)=="06eb7d6a69ee19e5fbdf749018d3d2abfa04bcbd1365db312eb86dc7169389b8");
        assert(sound_hash(0x298b2,0x1c)=="f66b1f6af8fc6887292c858bc0bc08cb2c022837887f2dff5a2fa095e8e60be2");
        for(unsigned ch=0;ch<6;++ch)
            assert(sound_hash(0x298d2+ch*0xa0,34)=="8191d57f8209c56e0b36a99bc69c116b37b1e221204279ee8050ed44968f412f");
        assert(!eon::AtariStartupSoundDispatchProjection::project_next(sound_ram,0));
        const auto second_sound=eon::AtariStartupSoundDispatchProjection::project_next(sound_ram,0x36);
        assert(second_sound && second_sound->return_pc==0x18e9a);
        assert(sound_hash(0x298a8,2)=="390400374360c53cad1385d026af51c012f7a8aa7cabdaa2cc6e47ea22b5cb0f");
        assert(sound_hash(0x298b2,16)=="9d1da0afe8381f9dcc1701444869d3ad1730915c7b08ecdbc3cd6e42b918c100");
        assert(sound_hash(0x298ca,4)=="2c01138bf1a126bc5985be38f895387d81c9be899fbadb7818883e0cc6a0c85e");
        assert(sound_hash(0x29972,18)=="fe6ed63b0b49aa439f511114e98b91a9bdd83273a53d661a93863dc75dbf16ac");
        for(const auto a:{0x298d2U,0x29a12U,0x29ab2U,0x29b52U,0x29bf2U})
            assert(sound_hash(a,34)=="8191d57f8209c56e0b36a99bc69c116b37b1e221204279ee8050ed44968f412f");
        assert(sound_hash(0x29c92,18)=="a8174089e004f34999c87cda0103ea16a5eb9bcde2e16b39c6ff379055aca8fd");
        const auto third_sound=eon::AtariStartupSoundDispatchProjection::project_next(sound_ram,0x37);
        assert(third_sound && third_sound->return_pc==0x18ea4);
        assert(!eon::AtariStartupSoundDispatchProjection::project_next(sound_ram,0x37));
        assert(eon::AtariStartupSoundDispatchProjection::project_counter(sound_ram));
        const auto counter=sound_ram.read(0x18888,2), control=sound_ram.read(0x2a49a,2);
        assert(counter && (*counter)[0]==0 && (*counter)[1]==7);
        assert(control && (*control)[0]==0 && (*control)[1]==3);
        assert(!eon::AtariStartupSoundDispatchProjection::project_counter(sound_ram));
        // The independent table check also accepts the already-written
        // pointer. This does not certify completion of the sound dispatch.
        assert(eon::AtariStartupRandomProjection::seed_from_source(sound_ram,0));
        assert(eon::AtariStartupRandomProjection::prepare_table(sound_ram));
        auto first_block=*ram;
        // $171f6 calls the cursor only after $26466 returns. The separate
        // cursor test below does not establish that full startup sequence.
        eon::AtariStartupTestClock::set(first_block,12);
        assert(eon::AtariStartupRandomProjection::seed_from_source(first_block,0));
        assert(eon::AtariStartupRandomProjection::prepare_table(first_block));
        assert(eon::AtariStartupPostResourcePrefixProjection::project(first_block));
        assert(!eon::AtariStartupPostResourcePrefixProjection::project(first_block));
        assert(eon::AtariStartupPostResourcePrefixProjection::admit_map_rng_page(first_block));
        assert(eon::AtariStartupPostResourcePrefixProjection::admit_map_rng_ranges(first_block));
        const auto block=eon::AtariStartupFirstMapBlockProjection::project(first_block);
        assert(block);
        constexpr const char* board_hashes[]={
            "cda76fd5c26dc348a4a06c4b26523b1b89584d7a80410f095883e725c3f6cee4",
            "9773ab77da3e5c1b03889c38f72c39bab12c91e9b0c5c74b1bb1ac478385b424",
            "498701178f27d451a0871ed7589d6936c557ebaade4ceae187ed15bda991c880"};
        constexpr std::uint16_t seeds[]={0xb7d8,0xb879,0xb87a};
        assert(block->stop_before_address==0x265aa && block->random_steps==614
            && block->final_seed==seeds[selection-1]);
        assert(eon::to_hex(eon::sha256(*first_block.read(0x13f8c,8)))==board_hashes[selection-1]);
        assert(eon::to_hex(eon::sha256(*first_block.read(0x140a2,4)))==
            "4a27b315f7ae08b02b351d2dcdfdb8a03690b4c5f6596b6245abfb3ccee26c29");
        assert(!eon::AtariStartupFirstMapBlockProjection::project(first_block));
        auto signed_test=first_block;
        const auto signed_after=eon::AtariStartupRandomProjection::step(signed_test,0);
        assert(signed_after && signed_after->table_address==
            static_cast<std::uint32_t>(0x196b4+static_cast<int>(seeds[selection-1]&0xfffeU)-0x10000));
        for(unsigned i=1;i<8;++i) {
            const auto part=eon::AtariStartupMapContinuationProjection::project_next(first_block);
            assert(part && part->stop_before_address==0x265aa);
        }
        assert(!eon::AtariStartupMapContinuationProjection::project_next(first_block));
        constexpr const char* all_boards[]={
            "34e102680f2f7f9f922023705a20c624504ff869cbf234cd688c81a287b37893",
            "662b5f8d6cb4411d3b6da0d6c67b962d16f5a0be9079391e0175255dbc3a748f",
            "aab7dfc83ae4fd0e8287c694415ca0efb8885c7315ab6b6a3c7993aff170d130"};
        constexpr const char* outputs[]={
            "bee8da8ed8e2047d335bb0182b2b8c4dfaa11214bff8656f2a937f05a833d83e",
            "c0d68c1ea2f541e301875dcc1bf9da05e808ba1c770d431584bfeccfe1e3bd5f",
            "3c63de889cb7273082b50b49f499dc9101819c81877ed070dc1e4227ebb9d8d7"};
        constexpr std::uint16_t all_seeds[]={0xfc34,0x0d0a,0x3b13};
        assert(eon::to_hex(eon::sha256(*first_block.read(0x13f8c,236)))==all_boards[selection-1]);
        assert(eon::to_hex(eon::sha256(*first_block.read(0x14078,160)))==outputs[selection-1]);
        const auto final_seed=*first_block.read(0x17064,2);
        assert(((final_seed[0]<<8U)|final_seed[1])==all_seeds[selection-1]);
        auto negative_index=*ram;
        assert(eon::AtariStartupRandomProjection::seed_from_source(negative_index,0x40000));
        assert(eon::AtariStartupRandomProjection::prepare_table(negative_index));
        assert(!eon::AtariStartupRandomProjection::step(negative_index,0));
        assert((*negative_index.read(0x17064,2))[0]==0x80);
        assert(eon::AtariStartupRandomProjection::seed_from_source(*ram,0));
        assert(!eon::AtariStartupRandomProjection::seed_from_source(*ram,0));
        assert(eon::AtariStartupRandomProjection::prepare_table(*ram));
        assert(!eon::AtariStartupRandomProjection::prepare_table(*ram));
        std::vector<std::uint8_t> random_trace;
        const auto append=[&](std::uint32_t value,unsigned bytes) {
            for(unsigned i=bytes;i>0;--i) random_trace.push_back(static_cast<std::uint8_t>(value>>((i-1)*8)));
        };
        for(const auto incoming:{0U,0xabcdef01U,0x12340000U,0xffffffffU}) {
            const auto random=eon::AtariStartupRandomProjection::step(*ram,incoming);
            assert(random);
            append(random->d0,4); append(random->table_address,4); append(random->seed,2);
        }
        assert(eon::to_hex(eon::sha256(random_trace))==
            "81bba23ec274fb745565930f1013183d5748e0f17afe442c6e37812018840cc4");
        assert(eon::AtariStartupMapPrefixProjection::project(*ram));
        assert(eon::to_hex(eon::sha256(*ram->read(0x14078,42))) ==
            "00a93ad6879b0fcaff1746ccd2c945e9a6f2e9791a7ca2b33e68e7b15c9c3510");
        assert(!eon::AtariStartupMapPrefixProjection::project(*ram));
        auto invalid_cursor=cursor;
        invalid_cursor.x=639;
        assert(!eon::AtariStartupCursorProjection::project(*ram,invalid_cursor));
        const auto cursor_result=eon::AtariStartupCursorProjection::project(*ram,cursor);
        assert(cursor_result && cursor_result->destination==0x748f0
            && cursor_result->stop_before_address==0x1859a && cursor_result->saved_bytes==256
            && cursor_result->written_bytes==240 && cursor.drawn==1 && cursor.enabled==0);
        assert(eon::to_hex(eon::sha256(*ram->read(0x183f8,256))) ==
            "190d9841fafede2748cac5bc4dd499595507ec76626d8ba21db4fdb73e5e4b1c");
        footprint.clear();
        for(unsigned row=0;row<16;++row) {
            const auto bytes=ram->read(0x748f0+row*160,16);
            assert(bytes);
            footprint.insert(footprint.end(),bytes->begin(),bytes->end());
        }
        assert(eon::to_hex(eon::sha256(footprint)) ==
            "118281c4677c242d39afed79567430270ade7cd8b1f25b09a98306bba8da5459");
        assert(!eon::AtariStartupCursorProjection::project(*ram,cursor));
        assert(!ram->read(0x71100,1));
        assert(eon::to_hex(eon::sha256(*ram->read(0xc8000,0x21c00))) ==
            "f2ac88817dfba2ecdabc68687e3feabca159f19950fdd7159a13dd47bd5dae84");
        assert(eon::to_hex(eon::sha256(*ram->read(0xe9c00,0xf400))) ==
            "2048800f50f02b1bd505a5572ef9d0e4730bdaaa5a26b2f2b4fe23fc8f08c371");
        if (selection != 1) {
            const auto image = ram->read(0x144cc,0x2880);
            const auto language = ram->read(0x65cc8,0x700);
            assert(image && language && std::equal(image->begin(),image->end(),load->image_144cc.begin())
                && std::equal(language->begin(),language->end(),load->language_65cc8.begin()));
            assert(ram->read(0x69400,0x1200));
        } else assert(!ram->read(0x69600,1));
        assert(!eon::AtariReloadVblPrefix::install_from_source(*ram));
        const auto queue = *ram->read(0x800,4);
        assert(queue[0]==0 && queue[1]==1 && queue[2]==0x88 && queue[3]==0x98);
        const auto saved_clock = *ram->read(0x18844,4);
        assert(saved_clock[0]==0x12 && saved_clock[1]==0x34
            && saved_clock[2]==0x56 && saved_clock[3]==0x78);
        const auto receipt = eon::AtariReloadVblPrefix::deliver(*ram);
        assert(receipt && receipt->next_pc==0x188f4 && receipt->a1==0x18860
            && receipt->d1_low==0x0504 && !receipt->palette_ffff825c
            && receipt->x_flag==0 && receipt->nzvc==0);
        const auto clock = *ram->read(0x18850,4);
        const auto countdown = *ram->read(0x18860,2);
        assert(clock[0]==0 && clock[1]==0 && clock[2]==0 && clock[3]==4);
        assert(countdown[0]==5 && countdown[1]==4 && (*ram->read(0x18896,1))[0]==1);
        assert(!eon::AtariReloadVblPrefix::deliver(*ram)); // $185da remains pending.
    }
}
