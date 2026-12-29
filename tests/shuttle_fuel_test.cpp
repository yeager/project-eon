#include "engine/deuteros_amiga_shuttle_fuel_eon.hpp"
#include "engine/deuteros_amiga_shuttle_fuel_value_eon.hpp"
#include "engine/deuteros_amiga_shuttle_crew_value_eon.hpp"
#include "engine/deuteros_amiga_shuttle_crew_overlay_eon.hpp"
#include "engine/deuteros_amiga_shuttle_engine_status_eon.hpp"
#include "engine/deuteros_amiga_shuttle_engine_status_overlay_eon.hpp"
#include "engine/deuteros_amiga_shuttle_cargo_eon.hpp"
#include "engine/deuteros_amiga_shuttle_cargo_overlay_eon.hpp"
#include "engine/deuteros_amiga_shuttle_eta_eon.hpp"
#include "engine/deuteros_amiga_shuttle_duration_eon.hpp"
#include "engine/deuteros_amiga_shuttle_caller_return_eon.hpp"
#include "engine/deuteros_amiga_shuttle_eta_overlay_eon.hpp"
#include "engine/deuteros_amiga_shuttle_fuel_overlay_eon.hpp"
#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    assert(argc == 3);
    assert(eon::deuteros_shuttle_fuel_admitted_language(0x0c33));
    assert(eon::deuteros_shuttle_fuel_admitted_language(0x0d0c));
    assert(eon::deuteros_shuttle_fuel_admitted_language(0x0d22));
    assert(!eon::deuteros_shuttle_fuel_admitted_language(0));
    auto zip = eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip",
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533");
    auto image = zip.extract_asset_by_sha256("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    assert(image);
    eon::AmigaAdf disk(*image);
    const auto stage = disk.bytes(0x5b000, 0x7d000);
    for (auto [selector, offset, stream, displacement, key] : {
            std::tuple{0xc33U,0x7837cU,0x1d37cU,0xee8U,"deuteros.amiga.shuttle-view.fuel"},
            {0xd0cU,0x143e6U,0x1d468U,0xfd4U,"deuteros.amiga.shuttle-view.fuel-french"},
            {0xd22U,0x16cb7U,0x1d4b9U,0x1025U,"deuteros.amiga.shuttle-view.fuel-german"}}) {
        for (unsigned field : {0U, 49U, 50U, 255U}) {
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
            for (auto [at,n] : {std::pair{0x30694U,0x24U},{0x1f9f6U,0xaU},{0x1fa06U,0x6aU},
                    {0x1fabcU,0x30U},{0x1fb00U,0x3aU},{0x1f9b8U,0x1aU},{0x1fc22U,0xe8U},{0x1f46eU,0x2f8U},
                    {0x1fe7aU,0x64U},{0x1fbe6U,8U},{0x306b8U,6U},{0x306beU,0x30U},
                    {0x1fbceU,0x18U},{0x306eeU,0x30U},{0x30720U,0x3cU},{0x3075eU,0x2eU},
                    {0x3078cU,0x26U},{0x30872U,0x1aU},{0x1faecU,0x12U},
                    {0x307faU,0x40U},{0x1ff08U,0x100U},{0x3083aU,0x38U},
                    {0x316f8U,0x8eU},{0x1fe6cU,0xeU},{0x1f9a4U,0xaU},
                    {0x3518eU,0x12U},{0x351aeU,0x1aU},{0x351f6U,0x46U},
                    {0x352b0U,0x60U},{0x1c3b8U,0x30U},
                    {0x302f8U,0xcU},{0x30542U,0x3eU},
                    {0x305bcU,0x1cU},{0x3036eU,0x10U},{0x30514U,0x2eU}})
                for(unsigned i=0;i<n;++i) add(at+i,stage[at+i]);
            const auto source = disk.bytes(offset, selector==0xd22 ? 22 : selector==0xd0c ? 20 : 19);
            for(unsigned i=0;i<source.size();++i) add(stream+i,source[i]);
            const auto crew = disk.bytes(selector==0xd22 ? 0x16ccd : selector==0xd0c ? 0x143fa : 0x7838f,
                selector==0xd0c ? 20 : 16);
            const auto crew_stream = stream + source.size();
            for(unsigned i=0;i<crew.size();++i) add(crew_stream+i,crew[i]);
            const auto prefix = disk.bytes(selector==0xd22 ? 0x16cdd : selector==0xd0c ? 0x1440e : 0x7839f,
                selector==0xd22 ? 20 : selector==0xd0c ? 21 : 19);
            const auto status = disk.bytes(selector==0xd22 ? 0x16d84 : selector==0xd0c ? 0x144ba : 0x7843f,
                selector==0xd22 ? 17 : selector==0xd0c ? 15 : 16);
            const unsigned status_at=selector==0xd22 ? 0x1d586 : selector==0xd0c ? 0x1d53c : 0x1d43f;
            const unsigned prefix_at=selector==0xd22 ? 0x1d4df : selector==0xd0c ? 0x1d490 : 0x1d39f;
            const unsigned cargo_disk=selector==0xd22 ? 0x16cfe : selector==0xd0c ? 0x1443a : 0x783c5;
            const unsigned free_disk=selector==0xd22 ? 0x1634a : selector==0xd0c ? 0x13acf : 0x77b0c;
            const unsigned cargo_at=selector==0xd22 ? 0x1d500 : selector==0xd0c ? 0x1d4bc : 0x1d3c5;
            const unsigned free_at=selector==0xd22 ? 0x1cb4c : selector==0xd0c ? 0x1cb51 : 0x1cb0c;
            const auto cargo=disk.bytes(cargo_disk,selector==0xd22 ? 13 : 12);
            const auto free=disk.bytes(free_disk,selector==0xd0c ? 6 : 5);
            const unsigned eta_disk=selector==0xd22 ? 0x170cd : selector==0xd0c ? 0x147fe : 0x78774;
            const unsigned eta_at=selector==0xd22 ? 0x1d8cf : selector==0xd0c ? 0x1d880 : 0x1d774;
            const auto eta=disk.bytes(eta_disk,13);
            for(unsigned i=0;i<eta.size();++i) add(eta_at+i,eta[i]);
            put(0x1c482+2*0xfe,eta_at-0x1c482,2);
            for(unsigned i=0;i<8;++i) add(0x1f904+i,7-i);
            for(unsigned i=0;i<cargo.size();++i) add(cargo_at+i,cargo[i]);
            for(unsigned i=0;i<free.size();++i) add(free_at+i,free[i]);
            put(0x1c482+2*0xca,cargo_at-0x1c482,2); put(0x1c482+2*0x50,free_at-0x1c482,2);
            put(0x1f978,0,4);
            for(unsigned i=0;i<prefix.size();++i) add(prefix_at+i,prefix[i]);
            for(unsigned i=0;i<status.size();++i) add(status_at+i,status[i]);
            put(0x1c482+2*0xcd,status_at-0x1c482,2);
            put(0x19d30,0x1a376,4); put(0x1a376,0,2); put(0x1a378,1,2); put(0x1a37c,field,1); put(0x1a37d,0,1); put(0x1a382,0,1);
            put(0x1a385,0,1);
            put(0x1a37e,field==49 ? 49 : 0,2);
            put(0x1a380,0,1); put(0x1378e,123456,4);
            put(0x222b6,0,4); put(0x222b2,0x21982,4);
            put(0x1c5da,selector,2); put(0x1c614,displacement,2);
            put(0x1c2c6,50,2); put(0x305ba,50,2);
            put(0x1fe54,0,1);
            put(0x1f168,0x90000,4); put(0x1f974,0x90295,4);
            put(0x1f98c,1,1); put(0x1f98e,1,1); put(0x1f99c,0x1f46e,4);
            put(0x1f9a0,1,4); put(0x1f97c,0x1c482,4);
            put(0x1f96c,0x1f964,4); put(0x1f970,0x1f8ec,4);
            for(unsigned i=0;i<8;++i) { add(0x1f964+i,15-i); add(0x1f94c+i,8-i); add(0x1f95c+i,12-i);
                add(0x1f8ec+i,7-i); add(0x1f8f4+i,7-i);
                add(0x1f93c+i,7-i); }
            // Foreground $1f8f4 is already part of the seeded background table.
            for(unsigned i=0;i<0x7d00;++i) add(0x90000+i,0xa5);
            assert(memory.apply(seed).accepted);
            const eon::DeuterosShuttlePlanetTextEon name{0x30694,0,0,"",4,0x90290,5};
            const auto checksum=memory.checksum();
            assert(!eon::advance_deuteros_shuttle_fuel_eon(memory,0x1a38e,name,"invalid"));
            assert(memory.checksum()==checksum);
            auto result=eon::advance_deuteros_shuttle_fuel_eon(memory,0x1a376,name,"fuel");
            assert(result && result->stop_before==(field>=50 ? 0x306b8 : 0x306ac));
            assert(result->text_key==key && result->position==0x905a2);
            using eon::deuteros_action_button_detail::read;
            assert(read(memory,0x1f974,4)==0x905a0+(selector==0xd22 ? 11 : selector==0xd0c ? 8 : 7));
            assert(read(memory,0x1f96c,4)==0x1f94c && read(memory,0x1f98c,1)==1);
            for(unsigned x=0;x<(selector==0xd22 ? 13 : selector==0xd0c ? 11 : 10);++x)
                for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                    const auto bits=stage[0x1f46e + (source[5+x]-0x20)*8+y];
                    assert(read(memory,0x905a2+x+y*40+p*8000,1)==
                        ((0xa5 & static_cast<unsigned char>(~bits)) | ((7-2*p)&bits)));
                }
            const auto fuel_cursor = read(memory,0x1f974,4);
            assert(fuel_cursor);
            const auto prior = memory;
            const auto before_value = memory.checksum();
            const auto value = eon::advance_deuteros_shuttle_fuel_value_eon(memory,0x1a376,*result,"fuel-value");
            if (field >= 50) {
                assert(!value && memory.checksum()==before_value);
            } else {
                assert(value && value->stop_before==0x306be && value->value==field && value->position==*fuel_cursor);
                result->stop_before=value->stop_before;
                assert(read(memory,0x1f96c,4)==0x1f95c && read(memory,0x1fe54,1)==0);
                assert(read(memory,0x1f974,4)==*fuel_cursor+3);
                const std::array<unsigned,3> digits{' ', field<10 ? unsigned(' ') : unsigned('0'+field/10),
                    unsigned('0'+field%10)};
                for(unsigned x=0;x<3;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                    const auto bits=stage[0x1f46e + (digits[x]-0x20)*8+y];
                    const auto background = read(prior,*fuel_cursor+x+y*40+p*8000,1).value();
                    const auto foreground = read(memory,0x1f95c+p*2+1,1).value();
                    assert(read(memory,*fuel_cursor+x+y*40+p*8000,1)==
                        ((background & static_cast<unsigned char>(~bits)) | (foreground & bits)));
                }
                const auto before_crew=memory.checksum();
                assert(!eon::advance_deuteros_shuttle_crew_value_eon(memory,0x1a38e,*result,"invalid"));
                assert(memory.checksum()==before_crew);
                assert(eon::advance_deuteros_shuttle_crew_value_eon(memory,0x1a376,*result,"crew"));
                assert(read(memory,0x1f96c,4)==0x1f8f4 && read(memory,0x1fe54,1)==0);
                const unsigned label_size=selector==0xd0c ? 10 : 6;
                assert(read(memory,0x1f974,4)==0x90a02+label_size+2);
                for(unsigned x=0;x<label_size+2;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                    const unsigned ch=x<label_size ? crew[9+x] : x==label_size ? ' ' : '0';
                    const auto bits=stage[0x1f46e + (ch-0x20)*8+y];
                    const auto bg=read(prior,0x90a02+x+y*40+p*8000,1).value();
                    const auto fg=read(memory,0x1f8f4+p*2+1,1).value();
                    assert(read(memory,0x90a02+x+y*40+p*8000,1)==
                        ((bg & static_cast<unsigned char>(~bits)) | (fg & bits)));
                }
            }
            const auto defs=eon::game_text_definitions();
            const auto d=std::ranges::find(defs,result->text_key,&eon::GameTextDefinition::id);
            assert(d!=defs.end());
            const std::array admitted{eon::AdmittedGameText{std::string(d->id),std::string(d->original_text),
                std::string(d->canonical_english),std::string(d->source_leaf),std::string(d->source_sha256),
                d->source_offset,d->source_size,std::string(d->source_language)}};
            eon::DeuterosAmigaTitlePlanarSurfaceSnapshot surface;
            surface.valid_pixels.resize(320*200,1); surface.color_indices.resize(320*200,3);
            surface.rgba.resize(320*200*4,17);
            const auto translator=eon::Translator::from_po_file(std::filesystem::path(argv[2])/"fr.po");
            const auto before=memory.checksum();
            assert(eon::localize_shuttle_fuel_overlay_eon(surface,*result,1,1,0x90000,admitted,"fr",
                translator,{1,2,3},0xffffffff));
            assert(memory.checksum()==before);
            if (field < 50) {
                result->stop_before=0x306ee;
                result->crew_position=0x90a02;
                result->crew_value_position=0x90a02+(selector==0xd0c ? 10 : 6);
                result->crew_key=selector==0xd0c ? "deuteros.amiga.shuttle-view.crew-french"
                    : selector==0xd22 ? "deuteros.amiga.shuttle-view.crew-german" : "deuteros.amiga.shuttle-view.crew";
                result->crew_source_offset=selector==0xd0c ? 0x14403 : selector==0xd22 ? 0x16cd6 : 0x78398;
                result->crew_source_size=selector==0xd0c ? 10 : 6;
                const auto c=std::ranges::find(defs,result->crew_key,&eon::GameTextDefinition::id);
                assert(c!=defs.end());
                const std::array crew_admitted{eon::AdmittedGameText{std::string(c->id),std::string(c->original_text),
                    std::string(c->canonical_english),std::string(c->source_leaf),std::string(c->source_sha256),
                    c->source_offset,c->source_size,std::string(c->source_language)}};
                const auto sv=eon::Translator::from_po_file(std::filesystem::path(argv[2])/"sv.po");
                assert(!eon::localize_shuttle_crew_overlay_eon(surface,*result,1,2,0x90000,crew_admitted,"sv",sv,{1,2,3},0xffffffff));
                assert(eon::localize_shuttle_crew_overlay_eon(surface,*result,1,1,0x90000,crew_admitted,"sv",sv,{1,2,3},0xffffffff));
                assert(!surface.text_overlays.empty() && surface.text_overlays.back().utf8=="Besättning:");
                result->stop_before=0x30720;
                result->status_position=0x90000+21*160+2;
                result->status_position=0x90000+21*160+2;
                result->status_label_position=0x90000+19*160+2;
                result->status_key=selector==0xd0c ? "deuteros.amiga.shuttle-view.not-installed-french"
                    : selector==0xd22 ? "deuteros.amiga.shuttle-view.not-installed-german"
                                       : "deuteros.amiga.shuttle-view.not-installed";
                result->status_label_key=selector==0xd0c ? "deuteros.amiga.shuttle-view.engine-is-french"
                    : selector==0xd22 ? "deuteros.amiga.shuttle-view.engine-is-german"
                                       : "deuteros.amiga.shuttle-view.engine-is";
                result->status_source_offset=selector==0xd0c ? 0x144bc : selector==0xd22 ? 0x16d86 : 0x78441;
                result->status_source_size=selector==0xd0c ? 12 : selector==0xd22 ? 14 : 13;
                result->status_label_source_offset=selector==0xd0c ? 0x14413 : selector==0xd22 ? 0x16ce2 : 0x783a4;
                result->status_label_source_size=selector==0xd0c ? 12 : selector==0xd22 ? 11 : 10;
                std::vector<eon::AdmittedGameText> tokens;
                for (auto k : {result->status_key,result->status_label_key}) {
                    const auto t=std::ranges::find(defs,k,&eon::GameTextDefinition::id);
                    assert(t!=defs.end());
                    tokens.push_back({std::string(t->id),std::string(t->original_text),std::string(t->canonical_english),
                        std::string(t->source_leaf),std::string(t->source_sha256),t->source_offset,t->source_size,
                        std::string(t->source_language)});
                }
                const auto before_surface=surface.runtime_memory_checksum;
                assert(!eon::localize_shuttle_engine_status_overlay_eon(surface,*result,1,1,0x90000,
                    std::span(tokens).first(1),"sv",sv,{1,2,3},0xffffffff,0xffffffff));
                assert(surface.runtime_memory_checksum==before_surface);
                assert(eon::localize_shuttle_engine_status_overlay_eon(surface,*result,1,1,0x90000,
                    tokens,"sv",sv,{1,2,3},0xffffffff,0xffffffff));
                assert(surface.text_overlays.back().utf8==sv.translate("Not Installed"));
                assert(memory.checksum()==before);
                result->stop_before=0x306ee;
                assert(eon::deuteros_shuttle_engine_status_index(0)==0xcd);
                assert(eon::deuteros_shuttle_engine_status_index(1)==0xce);
                assert(eon::deuteros_shuttle_engine_status_index(0x40)==0xcf);
                assert(eon::deuteros_shuttle_engine_status_index(0xc0)==0x30);
                result->crew_position=0x90a02;
                result->crew_value_position=0x90a02+(selector==0xd0c ? 10 : 6);
                const auto before_status=memory.checksum();
                assert(eon::advance_deuteros_shuttle_engine_status_eon(memory,0x1a376,*result,"status"));
                assert(memory.checksum()!=before_status);
                assert(read(memory,0x1f974,4)==0x90000+21*160+2+(selector==0xd0c ? 12 : selector==0xd22 ? 14 : 13));
                assert(read(memory,0x1f96c,4)==0x1f95c);
                const unsigned prefix_size=selector==0xd0c ? 12 : selector==0xd22 ? 11 : 10;
                for (auto [pos, chars, count, foreground] : {
                        std::tuple{0x90000U+19*160+2, std::span(prefix).subspan(5,prefix_size),prefix_size,0x1f93cU},
                        {0x90000U+21*160+2, std::span(status).subspan(2,status.size()-3),unsigned(status.size()-3),0x1f95cU}}) {
                    for(unsigned x=0;x<count;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                        const auto bits=stage[0x1f46e + (chars[x]-0x20)*8+y];
                        const auto fg=read(memory,foreground+2*p+1,1).value();
                        assert(read(memory,pos+x+y*40+p*8000,1)==((0xa5 & static_cast<unsigned char>(~bits)) | (fg & bits)));
                    }
                }
                result->stop_before=0x30720;
                const auto before_cargo=memory.checksum();
                const auto before_cargo_memory=memory;
                assert(!eon::advance_deuteros_shuttle_cargo_eon(memory,0x1a38e,*result,"invalid"));
                assert(memory.checksum()==before_cargo);
                assert(eon::advance_deuteros_shuttle_cargo_eon(memory,0x1a376,*result,"cargo"));
                assert(read(memory,0x1faec,2)==0x1002 && read(memory,0x1f96c,4)==0x1f93c);
                assert(read(memory,0x1f978,4)==0x903d0 && read(memory,0x1f974,4)==0x903d0);
                for (auto [pos, chars, count, foreground] : {
                        std::tuple{0x90150U,std::span(cargo).subspan(5,selector==0xd22 ? 7 : 6),
                            selector==0xd22 ? 7U : 6U,0x1f964U},
                        {0x90290U,std::span(free).first(selector==0xd0c ? 5 : 4),
                            selector==0xd0c ? 5U : 4U,0x1f93cU}}) {
                    for(unsigned x=0;x<count;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                        const auto bits=stage[0x1f46e + (chars[x]-0x20)*8+y];
                        const auto fg=read(memory,foreground+2*p+1,1).value();
                        const auto bg=read(before_cargo_memory,pos+x+y*40+p*8000,1).value();
                        assert(read(memory,pos+x+y*40+p*8000,1)==((bg & static_cast<unsigned char>(~bits)) | (fg & bits)));
                    }
                }
                result->stop_before=0x307fa;
                result->cargo_position=0x90150; result->free_position=0x90290;
                result->cargo_key=selector==0xd0c ? "deuteros.amiga.shuttle-view.cargo-french"
                    : selector==0xd22 ? "deuteros.amiga.shuttle-view.cargo-german" : "deuteros.amiga.shuttle-view.cargo";
                result->cargo_source_offset=cargo_disk+5; result->cargo_source_size=selector==0xd22 ? 7 : 6;
                result->free_key=selector==0xd0c ? "deuteros.amiga.shuttle-view.free-french"
                    : selector==0xd22 ? "deuteros.amiga.shuttle-view.free-german" : "deuteros.amiga.shuttle-view.free";
                result->free_source_offset=free_disk; result->free_source_size=selector==0xd0c ? 5 : 4;
                tokens.clear();
                for (auto k : {result->cargo_key,result->free_key}) {
                    const auto t=std::ranges::find(defs,k,&eon::GameTextDefinition::id);
                    assert(t!=defs.end());
                    tokens.push_back({std::string(t->id),std::string(t->original_text),std::string(t->canonical_english),
                        std::string(t->source_leaf),std::string(t->source_sha256),t->source_offset,t->source_size,
                        std::string(t->source_language)});
                }
                const auto cargo_surface=surface.runtime_memory_checksum;
                assert(!eon::localize_shuttle_cargo_overlay_eon(surface,*result,1,1,0x90000,
                    std::span(tokens).first(1),"sv",sv,{1,2,3},0xffffffff,0xffffffff));
                assert(surface.runtime_memory_checksum==cargo_surface);
                assert(eon::localize_shuttle_cargo_overlay_eon(surface,*result,1,1,0x90000,
                    tokens,"sv",sv,{1,2,3},0xffffffff,0xffffffff));
                const auto before_eta=memory;
                result->stop_before=0x307fa;
                assert(!eon::advance_deuteros_shuttle_eta_eon(memory,0x1a38e,*result,"invalid"));
                assert(memory.checksum()==before_eta.checksum());
                assert(eon::advance_deuteros_shuttle_eta_eon(memory,0x1a376,*result,"eta"));
                assert(read(memory,0x1f974,4)==0x90f10 && read(memory,0x1f96c,4)==0x1f904);
                assert(read(memory,0x1f978,4)==0x903d0);
                for(unsigned x=0;x<4;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                    const auto bits=stage[0x1f46e + (eta[5+x]-0x20)*8+y];
                    const auto at=0x90dd0+x+y*40+p*8000;
                    const auto bg=read(before_eta,at,1).value(), fg=read(memory,0x1f904+2*p+1,1).value();
                    assert(read(memory,at,1)==((bg & static_cast<unsigned char>(~bits)) | (fg & bits)));
                }
                result->stop_before=0x3083a; result->eta_position=0x90dd0;
                result->eta_source_offset=eta_disk+5;
                result->eta_key=selector==0xd0c ? "deuteros.amiga.shuttle-view.eta-french"
                    : selector==0xd22 ? "deuteros.amiga.shuttle-view.eta-german" : "deuteros.amiga.shuttle-view.eta";
                const auto et=std::ranges::find(defs,result->eta_key,&eon::GameTextDefinition::id);
                assert(et!=defs.end());
                const std::array eta_tokens{eon::AdmittedGameText{std::string(et->id),std::string(et->original_text),
                    std::string(et->canonical_english),std::string(et->source_leaf),std::string(et->source_sha256),
                    et->source_offset,et->source_size,std::string(et->source_language)}};
                assert(!eon::localize_shuttle_eta_overlay_eon(surface,*result,1,2,0x90000,eta_tokens,"sv",sv,{1,2,3},0xffffffff));
                assert(eon::localize_shuttle_eta_overlay_eon(surface,*result,1,1,0x90000,eta_tokens,"sv",sv,{1,2,3},0xffffffff));
                result->stop_before=0x3083a;
                const auto before_duration=memory;
                assert(!eon::advance_deuteros_shuttle_duration_eon(memory,0x1a38e,*result,"invalid"));
                assert(memory.checksum()==before_duration.checksum());
                assert(eon::advance_deuteros_shuttle_duration_eon(memory,0x1a376,*result,"duration"));
                assert(read(memory,0x1f974,4)==0x90f1b && read(memory,0x1fe54,1)==0);
                assert(read(memory,0x1f98c,1)==0 && read(memory,0x1f98e,1)==0);
                if (!field) assert(read(memory,0x354c6,4)==0 && read(memory,0x354ca,4)==2 && read(memory,0x354ce,2)==0);
                const std::string expected=field==49 ? "0001 283.56" : "0001 234.56";
                for(unsigned x=0;x<expected.size();++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
                    const auto bits=stage[0x1f46e + (expected[x]-0x20)*8+y];
                    const auto at=0x90f10+x+y*40+p*8000;
                    const auto bg=read(before_duration,at,1).value(), fg=read(memory,0x1f904+2*p+1,1).value();
                    assert(read(memory,at,1)==((bg & static_cast<unsigned char>(~bits)) | (fg & bits)));
                }
                result->stop_before=0x30870;
                const auto before_return=memory.checksum();
                assert(!eon::advance_deuteros_shuttle_caller_return_eon(memory,0x1a38e,*result));
                const auto caller=eon::advance_deuteros_shuttle_caller_return_eon(memory,0x1a376,*result);
                assert(caller && caller->next==0x2d4aa && caller->return_address==0x30586);
                assert(memory.checksum()==before_return);
            }
        }
    }
}
