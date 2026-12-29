#include "engine/deuteros_amiga_shuttle_ground_eon.hpp"
#include "engine/deuteros_amiga_shuttle_ground_overlay_eon.hpp"
#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    assert(argc == 3);
    auto zip = eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip",
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533");
    auto image = zip.extract_asset_by_sha256("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    assert(image);
    eon::AmigaAdf disk(*image);
    const auto stage = disk.bytes(0x5b000, 0x7d000);
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch seed{"seed",true,{}};
    const auto add = [&](unsigned at, unsigned value) {
        seed.effects.push_back({seed.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::linear,std::nullopt,at},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,value});
    };
    for (auto [addr,len] : {std::pair{0x3064cU,0x24U},
            {0x1fbceU,0x18U},{0x1fc22U,0xe8U},{0x1f46eU,0x2f8U}})
        for(unsigned i=0;i<len;++i) add(addr+i,stage[addr+i]);
    const auto put = [&](unsigned at,unsigned value,unsigned size) {
        for(unsigned i=0;i<size;++i) add(at+i,(value>>(8*(size-1-i)))&255);
    };
    put(0x19d30,0x1a376,4); put(0x1a376,1,4);
    put(0x1c5da,0xc33,2);
    put(0x1c622,0xfe9,2);
    for(unsigned i=0;i<15;++i) add(0x1d46b+i,stage[0x1d46b+i]);
    put(0x1f97c,0x1c482,4); put(0x1f168,0x90000,4);
    put(0x1f98c,1,1); put(0x1f98e,1,1); put(0x1f99c,0x1f46e,4);
    put(0x1f9a0,1,4); put(0x1f96c,0x1f964,4); put(0x1f970,0x1f8ec,4);
    put(0x1f974,0x90282,4);
    for(unsigned i=0;i<8;++i) add(0x1f964+i,15-i);
    for(unsigned i=0;i<0x7d00;++i) add(0x90000+i,0);
    assert(memory.apply(seed).accepted);
    const auto before=memory.checksum();
    assert(!eon::advance_deuteros_shuttle_ground_eon(memory,0x1a38e,"invalid"));
    assert(memory.checksum()==before);
    assert(eon::advance_deuteros_shuttle_ground_eon(memory,0x1a376,"ground"));
    using eon::deuteros_action_button_detail::read;
    assert(read(memory,0x1f974,4)==0x90290 && read(memory,0x1f98c,1)==1);
    for(unsigned x=0;x<14;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
        const auto bits=stage[0x1f46e + (stage[0x1d46b+x]-0x20)*8+y];
        assert(read(memory,0x90282+x+y*40+p*8000,1)==(static_cast<unsigned char>(15-(2*p+1))&bits));
    }
    const auto defs=eon::game_text_definitions();
    const auto d=std::ranges::find(defs,"deuteros.amiga.shuttle-view.ground",&eon::GameTextDefinition::id);
    assert(d!=defs.end());
    const std::array admitted{eon::AdmittedGameText{std::string(d->id),std::string(d->original_text),
        std::string(d->canonical_english),std::string(d->source_leaf),std::string(d->source_sha256),
        d->source_offset,d->source_size,std::string(d->source_language)}};
    eon::DeuterosAmigaTitlePlanarSurfaceSnapshot original;
    original.valid_pixels.resize(320*200,1); original.color_indices.resize(320*200,3);
    original.rgba.resize(320*200*4,17);
    const auto native_checksum=memory.checksum();
    for(const auto& [lang,expected] : {std::pair{"fr","En soute au sol"},std::pair{"de","Im Bodenhangar"}}) {
        const auto translator=eon::Translator::from_po_file(std::filesystem::path(argv[2])/(std::string(lang)+".po"));
        auto surface=original;
        assert(eon::localize_shuttle_ground_overlay_eon(surface,1,1,admitted,"en",translator,{1,2,3},0xffffffff));
        assert(surface==original);
        assert(eon::localize_shuttle_ground_overlay_eon(surface,1,1,admitted,lang,translator,{1,2,3},0xffffffff));
        assert(surface.text_overlays.size()==1 && surface.text_overlays[0].utf8==expected);
        assert(surface.text_overlays[0].x==16 && surface.text_overlays[0].y==16);
        assert(memory.checksum()==native_checksum);
    }
}
