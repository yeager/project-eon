#pragma once

#include "engine/deuteros_amiga_news_wait_blit_eon.hpp"
#include "deuteros_amiga_news_wait_return_test.hpp"

#include <algorithm>
#include <cassert>
#include <stdexcept>

// Called with the real post-clear checkpoint and its owned memory. No
// synthetic bitmap headers, pointers or pixels are introduced.
inline void test_deuteros_amiga_news_blt_bitmap(
    const eon::DeuterosAmigaNewsPostClearSetupEonResult& previous,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto next = memory;
    auto detached = previous;
    detached.data[6] = 0xff;
    const auto rejected = advance_deuteros_amiga_news_blt_bitmap(detached, graphics, next);
    if (rejected.accepted || next.checksum() != checksum)
        throw std::runtime_error("Deuteros News blit accepted detached arguments");
    const auto result = advance_deuteros_amiga_news_blt_bitmap(previous, graphics, next);
    if (!result.accepted) throw std::runtime_error("Deuteros News blit: " + result.error);
    assert(result.eon_synchronous_copy && !result.original_execution_observed
        && result.stop_before_address == 0x2e42c && result.copied_bytes == 11520);
    const auto copied_checksum = next.checksum();
    auto invalid_copy = result;
    --invalid_copy.copied_bytes;
    assert(!advance_deuteros_amiga_news_wait_blit(invalid_copy, graphics, next).accepted);
    auto wrong_graphics = graphics;
    wrong_graphics.library_token ^= 1U;
    assert(!advance_deuteros_amiga_news_wait_blit(result, wrong_graphics, next).accepted);
    const auto destination = read(next, previous.a1 + 8U, 4);
    assert(destination);
    const auto pixel_address = *destination + 57U * 40U + 8U;
    const auto pixel = next.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, pixel_address});
    assert(pixel);
    auto damaged = next;
    assert(damaged.apply({"test-deuteros-news-wait-blit-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, pixel_address},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint8_t>(*pixel ^ 1U)}}}).accepted);
    assert(!advance_deuteros_amiga_news_wait_blit(result, graphics, damaged).accepted);
    const auto wait = advance_deuteros_amiga_news_wait_blit(result, graphics, next);
    if (!wait.accepted) throw std::runtime_error("Deuteros News WaitBlit: " + wait.error);
    assert(wait.eon_synchronous_wait && !wait.original_execution_observed
        && wait.vector_offset == -0xe4 && wait.return_address == 0x2e430
        && wait.stop_before_address == 0x3973e && next.checksum() == copied_checksum);
    test_deuteros_amiga_news_wait_return(wait, clear, next);
    for (std::uint32_t plane = 0; plane < 4; ++plane) {
        const auto src = read(memory, previous.a0 + 8U + plane * 4U, 4);
        const auto dst = read(memory, previous.a1 + 8U + plane * 4U, 4);
        if (!src || !dst) throw std::runtime_error("Deuteros News blit test lost bitmap");
        for (std::uint32_t row = 0; row < 200; ++row) {
            for (std::uint32_t column = 0; column < 40; ++column) {
                const NativeRuntimeLocation destination_byte{NativeRuntimeAddressSpace::linear,
                    std::nullopt, *dst + row * 40U + column};
                const bool copied = row >= 57 && row < 153 && column >= 8 && column < 38;
                const auto expected = copied
                    ? memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt,
                        *src + (row - 57U) * 40U + column - 8U})
                    : memory.read_byte(destination_byte);
                if ((copied && !expected) || next.read_byte(destination_byte) != expected)
                    throw std::runtime_error("Deuteros News blit test found incorrect rectangle");
            }
        }
    }
    if (memory.checksum() != checksum)
        throw std::runtime_error("Deuteros News blit test mutated original fixture");
}
