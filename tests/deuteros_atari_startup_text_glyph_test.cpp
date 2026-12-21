#include "engine/deuteros_atari_startup_text_glyph.hpp"
#include <iostream>
#include <iterator>
#include <vector>

namespace {
void put(std::vector<std::uint8_t>& ram,std::uint32_t at,std::uint32_t value) {
    for(unsigned i=0;i<4;++i) ram[at+i]=static_cast<std::uint8_t>(value>>(24-i*8));
}
void append(std::vector<std::uint8_t>& bytes,std::uint32_t value) {
    for(unsigned i=0;i<4;++i) bytes.push_back(static_cast<std::uint8_t>(value>>(24-i*8)));
}
}

int main() {
    const std::vector<std::uint8_t> intro{std::istreambuf_iterator<char>(std::cin),{}};
    if(intro.size()!=0x5e600 || eon::to_hex(eon::sha256(intro))!=
        "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b") return 1;
    std::vector<std::uint8_t> ram(0x100000),owned(ram.size());
    std::copy(intro.begin(),intro.end(),ram.begin()+0xb000);
    std::fill_n(owned.begin()+0xb000,intro.size(),1);
    put(ram,0x16e40,0x71100);
    ram[0x178f4]=ram[0x178f6]=0;
    put(ram,0x17904,0x173d6); put(ram,0x17908,1);
    // The first $17b18 expansion repeats a space eight times after its
    // positioning command. This is only the raster portion of that service.
    put(ram,0x178d4,0x178cc); put(ram,0x178d8,0x17854);
    auto cursor=std::uint32_t{0x713f9};
    std::vector<eon::AtariStartupTextByteWrite> first_writes;
    for(unsigned i=0;i<8;++i) {
        put(ram,0x178dc,cursor);
        const auto glyph=eon::AtariStartupTextGlyphProjection::project(ram,owned,0x20);
        if(!glyph) return 6;
        first_writes.insert(first_writes.end(),glyph->writes.begin(),glyph->writes.end());
        cursor=glyph->next_cursor;
    }
    std::sort(first_writes.begin(),first_writes.end(),
        [](const auto& a,const auto& b){return a.address<b.address;});
    std::vector<std::uint8_t> first_pixels;
    for(const auto& write:first_writes) first_pixels.push_back(write.value);
    if(eon::to_hex(eon::sha256(first_pixels))!=
        "5341e6b2646979a70e57653007a1f310169421ec9bdd9f1a5648f75ade005af1") return 7;
    std::vector<std::uint8_t> transcript;
    for(unsigned ch=0x20;ch<0x80;++ch) for(unsigned parity=0;parity<2;++parity)
        for(unsigned color:{0U,1U,7U,15U}) {
            put(ram,0x178d4,0x17854+color*8);
            put(ram,0x178d8,0x17854+(15-color)*8);
            put(ram,0x178dc,0x71100+320+parity);
            const auto result=eon::AtariStartupTextGlyphProjection::project(ram,owned,ch);
            if(!result) return 2;
            for(const auto& write:result->writes) {
                append(transcript,write.address); transcript.push_back(write.value);
            }
            append(transcript,result->next_cursor);
        }
    if(eon::AtariStartupTextGlyphProjection::project(ram,owned,0x1f)) return 3;
    owned[0x173d6]=0;
    if(eon::AtariStartupTextGlyphProjection::project(ram,owned,0x20)) return 4;
    owned[0x173d6]=1; ram[0x17ba0]^=1;
    if(eon::AtariStartupTextGlyphProjection::project(ram,owned,0x20)) return 5;
    std::cout<<eon::to_hex(eon::sha256(transcript))<<'\n';
}
