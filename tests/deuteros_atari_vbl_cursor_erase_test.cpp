#include "engine/deuteros_atari_vbl_cursor_erase.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

namespace {
void put(std::vector<std::uint8_t>& b,unsigned a,std::uint32_t v,unsigned n) {
    for(unsigned i=0;i<n;++i) b[a+i]=static_cast<std::uint8_t>(v>>((n-i-1)*8));
}
}

int main(int argc,char** argv) {
    if(argc!=2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto track=eon::read_deuteros_atari_physical_raw_range(*disk,0x61e00,0x1200);
    assert(track);
    struct Fixture {
        unsigned enabled,drawn,x,y,return_pc;
        const char* screen_hash;
    };
    // Independent M68000 execution of $185da through the caller's RTS.
    const Fixture cases[]={
        {1,1,160,89,0x185e2,"0ae795684bbe31ab23b89ff9779896f20f033e24e5fab967d6317f9513148826"},
        {0,0,160,89,0x185fe,"0ae795684bbe31ab23b89ff9779896f20f033e24e5fab967d6317f9513148826"},
        {0,1,160,89,0x18694,"1ea1d5591f23b5b29902245b367efc9831da5b33280e5a8c4215308181eab4fc"},
        {0,1,80,10,0x18694,"e98256a6ff10ad593b3699b7e067da25ab4c011862a2b63b0a6bb814ebe17227"}
    };
    for(const auto& f:cases) {
        std::vector<std::uint8_t> ram(0x100000),owned(ram.size(),1);
        std::copy_n(track->begin()+0xfda,0x26,ram.begin()+0x185da);
        std::copy_n(track->begin()+0x105a,0x3c,ram.begin()+0x1865a);
        put(ram,0x17fd4,f.enabled,1); put(ram,0x17fd3,f.drawn,1);
        put(ram,0x18600,f.x,2); put(ram,0x18602,f.y,2); put(ram,0x2c056,0x71100,4);
        for(unsigned i=0;i<256;++i) ram[0x183f8+i]=static_cast<std::uint8_t>(i*17+3);
        for(unsigned i=0;i<32000;++i) ram[0x71100+i]=static_cast<std::uint8_t>(i*13+7);
        const auto initial=ram;
        assert(!eon::AtariVblCursorEraseProjection::project(0x188f4,ram,owned));
        auto bad=ram; bad[0x185da]^=1;
        assert(!eon::AtariVblCursorEraseProjection::project(0x185da,bad,owned));
        auto unknown=owned; unknown[0x17fd4]=0;
        assert(!eon::AtariVblCursorEraseProjection::project(0x185da,ram,unknown));
        if(!f.enabled && f.drawn) {
            unknown=owned; unknown[0x183f8]=0;
            assert(!eon::AtariVblCursorEraseProjection::project(0x185da,ram,unknown));
            bad=ram; put(bad,0x2c056,0xfffffff0,4);
            assert(!eon::AtariVblCursorEraseProjection::project(0x185da,bad,owned));
        }
        const auto receipt=eon::AtariVblCursorEraseProjection::project(0x185da,ram,owned);
        assert(receipt && receipt->stop_before_address==f.return_pc && ram==initial);
        for(const auto w:receipt->writes) ram[w.address]=w.value;
        assert(ram[0x17fd3]==(f.enabled?f.drawn:0));
        assert(eon::to_hex(eon::sha256(std::span(ram).subspan(0x71100,32000)))==f.screen_hash);
    }
}
