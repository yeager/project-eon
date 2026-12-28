#pragma once

#include "engine/millennium_dos_busy_bulletin_complex.hpp"
#include <cassert>

// This is an isolated renderer fixture, not a live input trace. Source code,
// font and strings come from admitted media. Only modeled state is initialized.
inline void test_millennium_dos_busy_mcga_complex(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs=0x4000, bs=0x6000, ds=0x6800;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"complex-mcga-unit-fixture",true,{}};
    const auto put=[&](std::uint16_t seg,unsigned at,std::uint8_t value) {
        setup.effects.push_back({setup.effects.size()+1U,{NativeRuntimeAddressSpace::dos_segmented,seg,at},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,value});
    };
    for(unsigned i=0;i<game.size();++i) put(cs,0x100U+i,game[i]);
    for(unsigned i=0;i<bank.size();++i) put(bs,i,bank[i]);
    for(unsigned i=0;i<driver.size();++i) put(ds,i,driver[i]);
    for(unsigned i=0;i<64000;++i) put(0xa000,i,1);
    assert(memory.apply(setup).accepted);
    setup={"complex-mcga-unit-state",true,{}};
    put(0,0x24c,0); put(0,0x24d,0); put(0,0x24e,ds&255); put(0,0x24f,ds>>8);
    put(cs,0x116,bs&255); put(cs,0x117,bs>>8); put(cs,0xda05,1);
    put(cs,0xdad7,1); put(cs,0xda46,2); put(cs,0xda47,0);
    put(cs,0xda48,0x69); put(cs,0xda49,6); put(cs,0xda4a,0x50); put(cs,0xda4b,1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation=1; seq.game_segment=cs; seq.eon_owned=true; seq.map_navigation=true;
    seq.busy_bulletin_active=true; seq.next_instruction=0xbe3c;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation=1; vga.function_zero_complete=true; vga.current_mode=0x13;
    std::vector<AdmittedGameText> tokens;
    for(const auto& d:game_text_definitions())
        tokens.push_back({std::string(d.id),std::string(d.original_text),std::string(d.canonical_english),
            std::string(d.source_leaf),std::string(d.source_sha256),d.source_offset,
            d.source_size,std::string(d.source_language)});
    const auto drawn=draw_millennium_dos_complex_bulletin_row(game,bank,driver,seq,memory,vga,ds,tokens,0);
    assert(drawn.accepted && drawn.memory && drawn.cells.size()==3 && drawn.checkpoint.next_instruction==0xbea0);
    assert(drawn.memory->read_dos_owned_byte(0xa000,48U*320U+16U));
    auto invalid=seq; invalid.eon_owned=false;
    assert(!draw_millennium_dos_complex_bulletin_row(game,bank,driver,invalid,memory,vga,ds,tokens,0).accepted);
    assert(!draw_millennium_dos_complex_bulletin_row(game,bank,driver,seq,memory,vga,ds,{},0).accepted);
}
