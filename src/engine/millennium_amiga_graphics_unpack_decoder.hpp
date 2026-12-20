#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

struct MillenniumAmigaUnpackWord {
    std::uint32_t address=0;
    std::uint16_t value=0;
};

struct MillenniumAmigaUnpackDecoded {
    std::vector<MillenniumAmigaUnpackWord> writes;
    std::uint32_t a4=0,a5=0,a6=0,a0=0,next_instruction=0;
    std::uint16_t d6=0,d7=0,d5=0,d2=0;
    bool command_pending=false, finished=false;
};

// Decode only the admitted first-stage stream, from its original entry.
// The caller chooses a word budget, so a checkpoint may fall inside a
// command. No CPU instructions are executed and no destination is mutated.
[[nodiscard]] inline std::optional<MillenniumAmigaUnpackDecoded>
millennium_amiga_graphics_unpack_decode(std::span<const std::uint8_t> stage,
    std::uint32_t allocation_begin,std::uint32_t allocation_end_exclusive,
    std::uint32_t word_budget) {
    constexpr std::uint32_t image_base=0x41000, image_size=0x24200, output_size=0x7d00;
    if (stage.size()!=image_size || word_budget>output_size/2
        || allocation_begin==0 || (allocation_begin&1U)
        || allocation_end_exclusive>0x1000000U || allocation_end_exclusive<allocation_begin
        || allocation_end_exclusive-allocation_begin<output_size
        || (allocation_begin<image_base+image_size && allocation_begin+output_size>image_base)
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c")
        return std::nullopt;
    MillenniumAmigaUnpackDecoded result;
    result.writes.reserve(word_budget);
    result.a4=0x42694; result.a5=allocation_begin; result.a6=allocation_begin;
    result.a0=allocation_begin; result.d6=20; result.d7=200; result.d5=4;
    result.next_instruction=0x419b4;
    enum class Command { literal, byte_repeat, word_repeat };
    Command command=Command::literal;
    std::uint32_t remaining=0;
    std::uint16_t repeated=0;
    auto read=[&](std::uint32_t address)->std::optional<std::uint8_t> {
        if (address<image_base || address-image_base>=stage.size()) return std::nullopt;
        return stage[address-image_base];
    };
    while (result.writes.size()<word_budget && !result.finished) {
        if (remaining==0) {
            const auto header=read(result.a4++);
            if (!header) return std::nullopt;
            result.d2=*header;
            if ((*header&0x40U)==0 && (*header&0x80U)==0) {
                command=Command::literal;
                remaining=*header ? *header : 256U;
            } else if ((*header&0x80U)==0) {
                command=Command::byte_repeat;
                const auto value=read(result.a4++);
                if (!value) return std::nullopt;
                repeated=static_cast<std::uint16_t>(*value*0x101U);
                result.d2=*header&0x3fU;
                remaining=result.d2 ? result.d2 : 65536U;
            } else {
                command=Command::word_repeat;
                if ((*header&0x40U)!=0) result.d2=*header&0x3fU;
                else {
                    const auto low=read(result.a4++);
                    if (!low) return std::nullopt;
                    result.d2=static_cast<std::uint16_t>(((*header&0x3fU)<<8U)|*low);
                }
                remaining=result.d2 ? result.d2 : 65536U;
                const auto high=read(result.a4),low=read(result.a4+1);
                if (!high || !low) return std::nullopt;
                repeated=static_cast<std::uint16_t>((std::uint32_t(*low)<<8U)|*high);
            }
        }
        std::uint16_t value=repeated;
        if (command==Command::literal) {
            const auto high=read(result.a4++),low=read(result.a4++);
            if (!high || !low) return std::nullopt;
            value=static_cast<std::uint16_t>((std::uint32_t(*high)<<8U)|*low);
        }
        if ((result.a5&1U) || result.a5<allocation_begin
            || result.a5-allocation_begin>output_size-2) return std::nullopt;
        result.writes.push_back({result.a5,value});
        result.a5+=2;
        if (--result.d6==0) {
            if (--result.d7!=0) {
                result.a6+=40; result.a5=result.a6; result.d6=20;
            } else if (--result.d5!=0) {
                result.a0+=8000;
                if (result.a0>=allocation_begin+output_size) result.a0-=output_size;
                result.a6=result.a0; result.a5=result.a6;
                result.d6=20; result.d7=200;
            } else {
                result.finished=true; result.next_instruction=0x41acc;
                // The final row branches to RTS before the command counter
                // decrement and, for word repeats, before advancing A4.
                result.command_pending=true;
                break;
            }
        }
        --remaining;
        if (command==Command::literal)
            result.d2=static_cast<std::uint16_t>((result.d2&0xff00U)|((result.d2-1U)&0xffU));
        else result.d2=static_cast<std::uint16_t>(result.d2-1U);
        if (command==Command::word_repeat && remaining==0) result.a4+=2;
        result.command_pending=remaining!=0;
        if (result.command_pending) {
            result.next_instruction=command==Command::literal ? 0x419c0U
                : command==Command::byte_repeat ? 0x41a26U : 0x41a70U;
        } else result.next_instruction=0x419b4;
    }
    return result;
}

} // namespace eon
