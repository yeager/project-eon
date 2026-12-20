#pragma once

#include "engine/millennium_amiga_palette_wait_interrupt.hpp"

namespace eon {

struct MillenniumAmigaPaletteWaitRecheck {
    std::uint32_t d0=0, d1=0, d2=0, next_instruction=0;
    bool counter_changed=false, dbra_taken=false;
};

// Resume only the first wait iteration after the explicitly delivered
// registered server has returned to the interrupted comparison. No further
// interrupts, OS returns or elapsed time are inferred.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteWaitRecheck>
millennium_amiga_palette_wait_recheck(std::span<const std::uint8_t> stage,
    const MillenniumAmigaPaletteWaitPrefix& wait,
    const MillenniumAmigaPaletteWaitInterrupt& interrupt,
    std::uint32_t owned_counter,bool eon_server_returned) {
    if (!eon_server_returned) return std::nullopt;
    const auto expected_wait=millennium_amiga_palette_wait_prefix(stage,
        wait.palette_return,0x42592,wait.sampled_counter);
    if (!expected_wait || wait.wait_call!=expected_wait->wait_call
        || wait.wait_return!=expected_wait->wait_return
        || wait.counter_address!=expected_wait->counter_address
        || wait.d0!=expected_wait->d0 || wait.d1!=expected_wait->d1
        || wait.d2!=expected_wait->d2 || wait.next_instruction!=expected_wait->next_instruction)
        return std::nullopt;
    const auto expected_interrupt=millennium_amiga_palette_wait_interrupt(
        stage,wait,wait.sampled_counter,true);
    if (!expected_interrupt || interrupt.interrupt_entry!=expected_interrupt->interrupt_entry
        || interrupt.counter_address!=expected_interrupt->counter_address
        || interrupt.counter_before!=expected_interrupt->counter_before
        || interrupt.counter_after!=expected_interrupt->counter_after
        || interrupt.pending_call!=expected_interrupt->pending_call
        || interrupt.call_return!=expected_interrupt->call_return
        || interrupt.wait_instruction!=expected_interrupt->wait_instruction
        || owned_counter!=interrupt.counter_after) return std::nullopt;
    MillenniumAmigaPaletteWaitRecheck result;
    result.d0=wait.d0; result.d1=wait.d1; result.d2=owned_counter;
    result.counter_changed=result.d1!=result.d2;
    if (!result.counter_changed) {
        result.next_instruction=0x424e6;
        return result;
    }
    // $424f0 is DBRA D0: only the low word is decremented.
    const auto low=static_cast<std::uint16_t>(result.d0-1U);
    result.d0=(result.d0&0xffff0000U)|low;
    result.dbra_taken=low!=0xffffU;
    result.next_instruction=result.dbra_taken?0x424e0:0x424f4;
    return result;
}

} // namespace eon
