#pragma once

#include "engine/deuteros_amiga_news_blt_bitmap_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitBlitEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::int32_t vector_offset = 0;
    std::uint32_t return_address = 0, stop_before_address = 0;
    bool eon_synchronous_wait = false, original_execution_observed = false;
};

// WaitBlit follows the synchronous Eon BltBitMap subset. The local RTS
// returns to $3973e, which is itself an RTS. Its caller is not established
// here. $39740 is a separate entry and is never reached by fallthrough.
[[nodiscard]] inline DeuterosAmigaNewsWaitBlitEonResult
advance_deuteros_amiga_news_wait_blit(
    const DeuterosAmigaNewsBltBitMapEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsWaitBlitEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_synchronous_copy || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation
        || !previous.selection_sequence || previous.stop_before_address != 0x2e42c
        || previous.source_bitmap != 0x25620 || previous.destination_bitmap != 0x12e3a
        || previous.copied_bytes != 11520 || !graphics.library_token
        || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x2e426, 12, "76fb83d291e0e3ab8ac438e34d17b0d2bd579ffed3d41d4beb02a30458a33814")
        || !matches(memory, 0x39738, 8, "3d317c36781193a2cbce18ba30f5092375fd97c2fbcef3f0f284dcbd9c5bb20c"))
        return reject("Deuteros News WaitBlit lacks its owned copy, caller or graphics token");

    // The Eon copy is synchronous. Verify the copied rectangle still
    // matches the live source before admitting a wait with no pending work.
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        const auto src = read(memory, previous.source_bitmap + 8U + plane * 4U, 4);
        const auto dst = read(memory, previous.destination_bitmap + 8U + plane * 4U, 4);
        if (!src || !dst || *src > 0x1000000U - 8000U || *dst > 0x1000000U - 8000U)
            return reject("Deuteros News WaitBlit plane pointers are unowned");
        for (std::uint32_t row = 0; row < 96; ++row) {
            const auto source = memory.read_linear_range(*src + row * 40U, 30);
            const auto destination = memory.read_linear_range(*dst + (row + 57U) * 40U + 8U, 30);
            if (!source || !destination || *source != *destination)
                return reject("Deuteros News WaitBlit copy no longer matches its source");
        }
    }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.vector_offset = -0xe4;
    result.return_address = 0x2e430;
    result.stop_before_address = 0x3973e;
    result.eon_synchronous_wait = true;
    result.accepted = true;
    return result;
}

} // namespace eon
