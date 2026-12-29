#include "engine/millennium_dos_research_secondary_mcga_draw.hpp"

#include <cassert>

void test_millennium_dos_research_secondary_mcga_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video) {
    using namespace eon;
    constexpr std::uint16_t cs=0x4000, vs=0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"secondary-mcga-draw-fixture",true,{}};
    const auto put=[&](std::uint16_t seg,unsigned at,std::uint8_t value) {
        setup.effects.push_back({setup.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,seg,at},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,value});
    };
    const auto word=[&](std::uint16_t seg,unsigned at,unsigned value) {
        put(seg,at,static_cast<std::uint8_t>(value)); put(seg,at+1,static_cast<std::uint8_t>(value>>8));
    };
    for (const auto& [start,count]:{std::pair{0x4e17U,0x38U},{0x04d8U,0x17U},
             {0x0498U,0x20U},{0x0124U,13U},{0x49caU,12U}})
        for(unsigned i=0;i<count;++i) put(cs,start+i,game[start-0x100U+i]);
    for (const auto& [start,count]:{std::pair{0U,0x13U},{0x30cU,0x14U},
             {0x572U,0xc0U},{0x815U,0x0bU}})
        for(unsigned i=0;i<count;++i) put(vs,start+i,video[start+i]);
    word(0,0x244,0); word(0,0x246,vs); word(cs,0x107,0xa000);
    put(cs,0xda13,6); put(cs,0xda05,1); put(cs,0x07d8,0);
    word(cs,0x07e2,64); word(cs,0x07e4,568); word(cs,0x07e6,52); word(cs,0x07e8,166);
    word(vs,0xa0,0); word(vs,0xa2,0xa000); word(vs,0xa4,0); word(vs,0xa6,0);
    word(vs,0xa8,199); word(vs,0xaa,319); put(vs,0xb4,7); put(vs,0xb0,0);
    for(unsigned i=0;i<0x38;++i) put(cs,0x4cd1+i,static_cast<std::uint8_t>(i));
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation=1; vga.current_mode=0x13; vga.function_zero_complete=true;
    MillenniumDosSecondaryGeometry geometry;
    geometry.accepted=true; geometry.return_instruction=0x4d5f; geometry.resume_target=0x4e17;
    geometry.mouse_requests={{{8,52,166},{7,64,568}}};
    const auto draw=draw_millennium_dos_mcga_secondary_rectangle(game,memory,vga,1,cs,geometry,video,vs);
    assert(draw.accepted && !draw.requires_vga_port_commit && draw.next_instruction==0x9fcd);
    assert(memory.apply(draw.effects).accepted);
    const auto pixel=[&](unsigned x,unsigned y) { return memory.read_dos_owned_byte(0xa000,y*320+x); };
    assert(pixel(32,52)==7 && pixel(280,171)==7);
    assert(pixel(28,48)==8 && pixel(32,48)==12);
    assert(!pixel(27,48));
    vga.current_mode=0x0e;
    assert(!draw_millennium_dos_mcga_secondary_rectangle(game,memory,vga,1,cs,geometry,video,vs).accepted);
}
