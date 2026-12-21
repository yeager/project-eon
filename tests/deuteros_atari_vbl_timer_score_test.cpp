#include "engine/deuteros_atari_vbl_timer_score.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

namespace {
void put(std::vector<std::uint8_t>& b,unsigned a,std::uint32_t v,unsigned n) {
    for(unsigned i=0;i<n;++i) b[a+i]=static_cast<std::uint8_t>(v>>((n-i-1)*8));
}
std::uint32_t get(const std::vector<std::uint8_t>& b,unsigned a,unsigned n) {
    std::uint32_t v=0;
    for(unsigned i=0;i<n;++i) v=(v<<8)|b[a+i];
    return v;
}
}

int main(int argc,char** argv) {
    if(argc!=2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto track=eon::read_deuteros_atari_physical_raw_range(*disk,0x63000,0x1200);
    assert(track);
    const auto code=std::span(*track).subspan(0x162,0xb4);
    struct Fixture {
        unsigned pause,halt;
        std::uint32_t last;
        unsigned rem,sub,frac;
        std::uint32_t amount,time,score;
        unsigned ticks,flag5c,flag5d,flag5e,fraction;
        const char* bank_hash;
    };
    // Expected values from independent M68000 execution of $18962..$18a16.
    const Fixture cases[]={
        {0,0,100,0,0,100,7,0xfffffffc,0xfffffff0,4,0,0,0,100,
         "a3cc4cea269a23998a4c330e96f26168fa782b1aa15a0ce8c93bcafa5b926a77"},
        {0,0,100,196,9998,65535,0x10003,0xfffffffc,0xfff3,0x264a,1,1,0,2,
         "6417300d057f38cba2b5ab876f1dfc11b2d9e398d33b95cfa3d1ae7abc71aad9"},
        {1,0,100,196,0,100,7,0xfffffff8,0xfffffff7,0,0,1,0,107,
         "aa700b06b7e6132b026a93fde4d2797a5bd9b921b84ff9ae075126f50fc93203"},
        {0,1,100,196,0,100,7,0xfffffffc,0xfffffff0,4,0,1,0,100,
         "a3cc4cea269a23998a4c330e96f26168fa782b1aa15a0ce8c93bcafa5b926a77"},
        {0,0,0xfffffffe,198,0,100,7,0xfffffffc,0xfffffff0,4,0,0,0,100,
         "a3cc4cea269a23998a4c330e96f26168fa782b1aa15a0ce8c93bcafa5b926a77"},
        {0,0,100,196,196,9999,7,0xfffffffc,0xfffffff7,0,1,1,1,6,
         "aa700b06b7e6132b026a93fde4d2797a5bd9b921b84ff9ae075126f50fc93203"}
    };
    for(const auto& f:cases) {
        std::vector<std::uint8_t> ram(0x18a16),owned(ram.size(),1);
        std::copy(code.begin(),code.end(),ram.begin()+0x18962);
        for(const auto [a,v,n]:std::initializer_list<std::array<std::uint32_t,3>>{
            {0x18892,f.pause,1},{0x1885d,f.halt,1},{0x18844,f.last,4},
            {0x18848,f.rem,2},{0x1884a,200,2},{0x1884c,f.amount,4},
            {0x1888e,f.frac,2},{0xb788,f.sub,2},{0xb78a,0x12345678,4},
            {0x170f6,0xfffffff8,4},{0xb78e,0xfffffff0,4}})
            put(ram,a,v,n);
        for(unsigned i=0;i<25;++i) put(ram,0xb792+i*4,0x10203040+i,4);
        const auto initial=ram;
        assert(!eon::AtariVblTimerScoreProjection::project(0x188f4,ram,owned));
        auto bad=ram; bad[0x18962]^=1;
        assert(!eon::AtariVblTimerScoreProjection::project(0x18962,bad,owned));
        auto unknown=owned; unknown[0x18892]=0;
        assert(!eon::AtariVblTimerScoreProjection::project(0x18962,ram,unknown));
        const auto receipt=eon::AtariVblTimerScoreProjection::project(0x18962,ram,owned);
        assert(receipt && receipt->stop_before_address==0x18a16 && ram==initial);
        for(const auto w:receipt->writes) ram[w.address]=w.value;
        assert(get(ram,0x170f6,4)==f.time && get(ram,0xb78e,4)==f.score
            && get(ram,0xb788,2)==f.ticks && get(ram,0x1885c,1)==f.flag5c
            && get(ram,0x1885d,1)==f.flag5d && get(ram,0x1885e,1)==f.flag5e
            && get(ram,0x1888e,2)==f.fraction);
        assert(eon::to_hex(eon::sha256(std::span(ram).subspan(0xb792,100)))==f.bank_hash);
        assert(get(ram,0xb78a,4)==(!f.pause && f.sub+4>=200 ? 0x12345679U : 0x12345678U));
        if(f.last==0xfffffffe) assert(get(ram,0x18844,4)==2 && get(ram,0x18848,2)==198);
    }
}
