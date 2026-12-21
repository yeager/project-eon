#include "engine/deuteros_atari_startup_text_commands.hpp"
#include <iostream>
#include <iterator>

namespace {
void put(std::vector<std::uint8_t>& ram,std::uint32_t at,std::uint32_t v) {
    for(unsigned i=0;i<4;++i) ram[at+i]=static_cast<std::uint8_t>(v>>(24U-i*8U));
}
void append(std::vector<std::uint8_t>& bytes,std::uint32_t v) {
    for(unsigned i=0;i<4;++i) bytes.push_back(static_cast<std::uint8_t>(v>>(24U-i*8U)));
}
void record(std::vector<std::uint8_t>& bytes,const eon::AtariStartupTextCommandReceipt& r) {
    for(const auto& w:r.writes) { append(bytes,w.address); bytes.push_back(w.value); }
    for(const auto v:{r.cursor,r.line_start,r.foreground,r.background}) append(bytes,v);
}
void commit(std::vector<std::uint8_t>& ram,const eon::AtariStartupTextCommandReceipt& r) {
    for(const auto& w:r.writes) ram[w.address]=w.value;
    put(ram,0x178dc,r.cursor); put(ram,0x178e0,r.line_start);
    put(ram,0x178d4,r.foreground); put(ram,0x178d8,r.background);
}
}

int main() {
    const std::vector<std::uint8_t> intro{std::istreambuf_iterator<char>(std::cin),{}};
    if(intro.size()!=0x5e600 || eon::to_hex(eon::sha256(intro))!=
        "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b") return 1;
    std::vector<std::uint8_t> ram(0x100000),owned(ram.size());
    std::copy(intro.begin(),intro.end(),ram.begin()+0xb000);
    std::fill_n(owned.begin()+0xb000,intro.size(),1);
    put(ram,0x16e40,0x71100); put(ram,0x178d4,0x178cc);
    put(ram,0x178d8,0x17854); put(ram,0x178dc,0x75c90);
    put(ram,0x178e0,0x75c90); put(ram,0x178e4,0x144cc);
    ram[0x178f4]=ram[0x178f6]=0;
    put(ram,0x17904,0x173d6); put(ram,0x17908,1);
    std::vector<std::uint8_t> transcript;
    const auto first=eon::AtariStartupTextCommandProjection::string(ram,owned,0xf9);
    if(!first || first->writes.size()!=256) return 2;
    record(transcript,*first); commit(ram,*first);
    for(const unsigned index:{0xa0U,0U,1U,2U,3U,7U}) {
        const auto result=eon::AtariStartupTextCommandProjection::compressed(ram,owned,index);
        if(!result) return 3;
        record(transcript,*result);
    }
    owned[0x156fc]=0;
    if(eon::AtariStartupTextCommandProjection::string(ram,owned,0xf9)) return 4;
    owned[0x156fc]=1; ram[0x156fc]=3;
    if(eon::AtariStartupTextCommandProjection::string(ram,owned,0xf9)) return 5;
    ram[0x178f6]=1;
    if(eon::AtariStartupTextCommandProjection::compressed(ram,owned,0xa0)) return 6;
    std::cout<<eon::to_hex(eon::sha256(transcript))<<'\n';
}
