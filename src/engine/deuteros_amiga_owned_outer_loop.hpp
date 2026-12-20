#pragma once

#include "engine/bounded_memory_transfer.hpp"
#include "engine/deuteros_amiga_owned_commands.hpp"
#include "data/m68k_executor.hpp"
#include "data/sha256.hpp"

#include <array>
#include <algorithm>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace eon {

struct DeuterosAmigaOuterInputRoute {
    std::uint32_t next_instruction=0;
    std::uint32_t d0=0;
    std::uint32_t caller_return=0;
    std::uint32_t fade_return=0;
    std::uint32_t library=0;
    std::uint16_t status_register=0;
    std::uint64_t instructions_executed=0;
    std::vector<m68k::BranchCheckpoint> branch_checkpoints;

    DeuterosAmigaOuterInputRoute() = default;
    DeuterosAmigaOuterInputRoute(std::uint32_t next, std::uint32_t register_zero,
        std::uint32_t caller=0, std::uint32_t fade=0, std::uint32_t library_base=0,
        std::uint16_t status=0, std::uint64_t instruction_count=0,
        std::vector<m68k::BranchCheckpoint> branches={})
        : next_instruction(next), d0(register_zero), caller_return(caller),
          fade_return(fade), library(library_base), status_register(status),
          instructions_executed(instruction_count), branch_checkpoints(std::move(branches)) {}
};

template<class Read,class Write>
DeuterosAmigaOuterInputRoute execute_deuteros_amiga_owned_outer_transition(
    std::uint32_t instruction,std::uint32_t d0,Read read,Write write);

template<class Read, class Write>
DeuterosAmigaOuterInputRoute execute_deuteros_amiga_owned_secondary_input(
    const std::span<const std::uint8_t> code, const std::uint8_t port_value,
    const std::uint32_t initial_d0, Read read, Write write,
    const std::span<const std::uint8_t> scheduler_call_code = {}) {
    constexpr std::uint32_t scheduler = 0x2181c;
    constexpr std::uint32_t transition = 0x21982;
    if (code.size() != 0x34U
        || to_hex(sha256(code))
            != "82eaf3c25827471bcc4005c155722c63bd6913af294677ab592162b13904fd86")
        throw std::runtime_error("Deuteros secondary input source span is unavailable");

    std::uint32_t d0 = initial_d0;
    std::uint16_t sr = 0;
    std::vector<m68k::BranchCheckpoint> branches;
    std::uint64_t instructions = 1; // BTST.B #6, port
    const auto move_flags = [&](std::uint32_t value, std::uint32_t sign) {
        sr = static_cast<std::uint16_t>((sr & 0xfff0U)
            | ((value & sign) ? 8U : 0U) | (value == 0 ? 4U : 0U));
    };
    const auto test_bit = [&](bool clear) {
        sr = static_cast<std::uint16_t>((sr & 0xfffbU) | (clear ? 4U : 0U));
    };
    const auto branch = [&](std::uint32_t pc, std::uint32_t target, bool taken) {
        branches.push_back({pc, sr, target, taken});
        ++instructions;
    };
    test_bit((port_value & 0x40U) == 0);
    const bool latch_store_executed = (port_value & 0x40U) == 0;
    branch(0x21866, 0x21870, !latch_store_executed);
    if (latch_store_executed) { move_flags(1, 0x80); ++instructions; }
    const auto first_latch = static_cast<std::uint8_t>(read(0x2171e, 1));
    move_flags(first_latch, 0x80); ++instructions;
    branch(0x21876, 0x21880, first_latch != 0);
    bool take_counter = false;
    if (first_latch == 0) {
        const auto second_latch = latch_store_executed ? 1U : read(0x21720, 1);
        move_flags(second_latch, 0x80); ++instructions;
        take_counter = second_latch != 0;
        branch(0x2187e, 0x21882, take_counter);
    }
    std::uint32_t pc = scheduler;
    if (!take_counter) {
        branch(0x21880, scheduler, true);
    } else {
        const auto counter = static_cast<std::uint16_t>(read(0x21696, 2));
        d0 = (d0 & 0xffff0000U) | counter;
        move_flags(counter, 0x8000); ++instructions;
        test_bit((counter & 1U) == 0); ++instructions;
        branch(0x2188c, scheduler, (counter & 1U) != 0);
        if ((counter & 1U) == 0) {
            branch(0x2188e, transition, true);
            pc = transition;
        }
    }
    if(pc==transition){
        auto route=execute_deuteros_amiga_owned_outer_transition(
            transition,d0,read,write);
        write(0xbfe001, MemoryTransferElementWidth::byte, port_value);
        if (latch_store_executed)
            write(0x21720, MemoryTransferElementWidth::byte, 1);
        route.status_register=sr;
        route.instructions_executed=instructions;
        route.branch_checkpoints=std::move(branches);
        return route;
    }
    write(0xbfe001, MemoryTransferElementWidth::byte, port_value);
    if (latch_store_executed)
        write(0x21720, MemoryTransferElementWidth::byte, 1);
    DeuterosAmigaOuterInputRoute route;
    route.next_instruction = pc;
    if(pc==scheduler&&!scheduler_call_code.empty()){
        // The hash-bound secondary routine returns to the JSR at $2181c.
        // Verify those caller bytes before resuming at the scheduler target.
        if(scheduler_call_code.size()!=6U
            ||to_hex(sha256(scheduler_call_code))
                !="91c2210c9aae535291275c95f4f39367c59bb37924438e9fa86f461e5dfe3d3a")
            throw std::runtime_error("Deuteros scheduler caller span is unavailable");
        route.next_instruction=0x21380;
    }
    route.d0 = d0;
    route.status_register = sr;
    route.instructions_executed = instructions;
    route.branch_checkpoints = std::move(branches);
    return route;
}

template<class Read,class Write>
std::uint32_t restart_deuteros_amiga_owned_loop(Read read,Write write){
    using Width=MemoryTransferElementWidth;
    std::uint32_t d0=0;
    write(0x22a30,Width::byte,0);
    std::uint16_t channels=15;
    stage_deuteros_amiga_owned_sound(d0,channels,read,write);
    write(0x21720,Width::word,0);
    write(0x2171e,Width::word,0);
    write(0x210f2,Width::word,1);
    return d0;
}

// $224a2 restores the owned vector operand and emits raw audio-control
// writes; $22a5a then resets the software descriptors. These writes alone
// are not a host-audio acknowledgement or a hardware readback model.
template<class Read,class Write>
std::uint32_t execute_deuteros_amiga_owned_cleanup(Read read,Write write){
    using Width=MemoryTransferElementWidth;
    write(0x6c,Width::longword,read(0x224e6,4));
    for(std::uint32_t channel=0;channel<4;++channel)
        write(0xdff0a8+channel*16,Width::word,0);
    write(0xdff096,Width::word,15);
    write(0x22a30,Width::byte,0);
    std::uint32_t d0=0;
    std::uint16_t channels=15;
    stage_deuteros_amiga_owned_sound(d0,channels,read,write);
    return d0;
}

// Follow the local cleanup prefix, retaining the primary BSR's return site.
// Stop before fade service calls or the asynchronous counter read.
template<class Read,class Write>
DeuterosAmigaOuterInputRoute execute_deuteros_amiga_owned_outer_transition(
    std::uint32_t instruction,std::uint32_t d0,Read read,Write write){
    using Width=MemoryTransferElementWidth;
    const auto caller_return=instruction==0x21850?0x21854U:0U;
    if(instruction==0x21850)instruction=0x218cc;
    if(instruction==0x21982){
        d0=(d0&0xffff0000U)|read(0x21704,2);
        const auto selector=d0&0xffU; // Original CMP.B, not CMP.W.
        if(selector>2)return {0x21380,d0,0};
        if(selector<2)write(0x21704,Width::word,1);
        instruction=0x218cc;
    }
    if(instruction!=0x21892&&instruction!=0x218cc)
        throw std::runtime_error("Unsupported Deuteros outer transition instruction");
    const bool restart=instruction==0x21892;
    d0=read(0x2126a,4);
    if(d0!=0){
        write(0x2229a,Width::word,0x100);
        write(0x207ea,Width::byte,0);
        return {0x222ac,d0,caller_return,restart?0x2189eU:0x218d8U};
    }
    // $22a5a tail-calls the existing native $22ab8 software staging routine.
    d0=0;
    write(0x22a30,Width::byte,0);
    std::uint16_t channels=15;
    stage_deuteros_amiga_owned_sound(d0,channels,read,write);
    return {restart?0x218a8U:0x218e2U,d0,caller_return};
}

// The caller validates the ordered port observation before publishing this
// private transaction. Values are raw port bytes, not host button meanings.
template<class Read,class Write>
DeuterosAmigaOuterInputRoute execute_deuteros_amiga_owned_outer_input(
    std::uint32_t instruction,std::uint8_t value,std::uint32_t d0,Read read,Write write){
    using Width=MemoryTransferElementWidth;
    if(instruction==0x217e4){
        write(0xbfe001,Width::byte,value|2U);
        d0=(d0&0xffff0000U)|read(0x21704,2);
        return {0x21926,d0,0x217f6};
    }
    if(instruction==0x218be){
        write(0xbfe001,Width::byte,value);
        if((value&0x40U)==0)return {0x218be,d0};
        // $217f6 re-enters the loop without reloading the original resource.
        d0=restart_deuteros_amiga_owned_loop(read,write);
        return {0x21816,d0};
    }
    if(instruction==0x222ac){
        write(0xdff01f,Width::byte,value);
        if((value&0x20U)==0)return {0x222ac,d0};
        for(std::uint32_t index=0;index<16;++index){
            auto color=read(0x12ecc+index*2,2);
            if(color>=0x100U)color-=0x100U;
            if((color&0xffU)>=0x10U)color-=0x10U;
            if((color&15U)!=0)--color;
            write(0x12ecc+index*2,Width::word,color);
        }
        return {0x222fc,(d0&0xffff0000U)|16U,0,0,read(0x12fec,4)};
    }
    const auto counter_word=[&](){
        const auto counter=read(0x21696,2);
        d0=(d0&0xffff0000U)|counter;
        return counter;
    };
    if(instruction==0x21822){
        write(0xdff016,Width::byte,value);
        // BTST #10 against memory tests bit 10 modulo 8 in the byte.
        if((value&4U)==0)write(0x21721,Width::byte,1);
        if(read(0x2171e,1)==0&&read(0x21721,1)!=0&&(counter_word()&1U)==0)
            return execute_deuteros_amiga_owned_outer_transition(0x21850,d0,read,write);
        if(read(0x210f4,1)!=0)
            return execute_deuteros_amiga_owned_outer_transition(0x21892,d0,read,write);
        return {0x2185e,d0};
    }
    if(instruction==0x2185e){
        throw std::runtime_error("Deuteros secondary input requires its hash-bound instruction span");
    }
    throw std::runtime_error("Unsupported Deuteros outer input instruction");
}

// The primary POTINP branch is connected to its loaded instruction bytes.
template<class Read,class Write>
DeuterosAmigaOuterInputRoute execute_deuteros_amiga_owned_primary_input(
    std::span<const std::uint8_t> code,std::uint8_t value,std::uint32_t d0,Read read,Write write){
    if(code.size()!=0x3cU || to_hex(sha256(code))
        !="21e88ea2d99122f66e1b39561a644eb4d0ea8f1ce6062fc5e7c05749c145867e")
        throw std::runtime_error("Deuteros primary input source span is unavailable");
    return execute_deuteros_amiga_owned_outer_input(0x21822,value,d0,read,write);
}

template<class Read,class Write>
DeuterosAmigaOuterInputRoute execute_deuteros_amiga_owned_outer_input(
    std::uint32_t instruction,std::uint8_t value,std::uint32_t d0,Read read,Write write,
    const std::span<const std::uint8_t> secondary_input_code,
    const std::span<const std::uint8_t> scheduler_call_code={}){
    if(instruction==0x2185e)
        return execute_deuteros_amiga_owned_secondary_input(secondary_input_code,value,d0,
            read,write,scheduler_call_code);
    return execute_deuteros_amiga_owned_outer_input(instruction,value,d0,read,write);
}

} // namespace eon
