#pragma once

#include "engine/deuteros_amiga_news_wait_packed_eon.hpp"

#include <cassert>
#include <stdexcept>

// Invoke after the real-media News stream has reached $1ff08. All writes
// remain in a private copy of that checkpoint.
inline void test_deuteros_amiga_news_wait_packed(
    const eon::DeuterosAmigaNewsWaitModeEonResult& mode,
    const eon::DeuterosAmigaActionReturnEonResult& stream,
    const eon::DeuterosAmigaNewsPostPlanarEonResult& clear,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    auto next = memory;
    const auto before = next.checksum();
    auto stale = mode;
    ++stale.generation;
    assert(!advance_deuteros_amiga_news_wait_packed(stale, stream, clear, graphics, next).accepted);
    assert(next.checksum() == before);
    auto bad_stream = stream;
    bad_stream.checkpoint.stop_before_address = 0x1f3e0;
    assert(!advance_deuteros_amiga_news_wait_packed(mode, bad_stream, clear, graphics, next).accepted);
    assert(next.checksum() == before);
    // The existing mode-one entry must reject the mode-nine source.
    assert(!advance_deuteros_amiga_action_packed_text(stream.checkpoint, graphics, next).accepted);
    assert(next.checksum() == before);
    auto invalid_clear = clear;
    invalid_clear.cleared_bytes = 0;
    assert(!advance_deuteros_amiga_news_wait_packed(mode, stream, invalid_clear, graphics, next).accepted);
    assert(next.checksum() == before);
    const auto packed = advance_deuteros_amiga_news_wait_packed(mode, stream, clear, graphics, next);
    if (!packed.accepted) throw std::runtime_error("Deuteros News packed fixture: " + packed.error);
    assert(packed.checkpoint.text_key == "deuteros.amiga.title.earth"
        && packed.checkpoint.glyph_count == 4 && packed.checkpoint.next_index == mode.detail);
    const auto label = advance_deuteros_amiga_news_wait_label(mode, packed, clear, graphics, next);
    if (!label.accepted) throw std::runtime_error("Deuteros News label fixture: " + label.error);
    assert(label.checkpoint.stop_before_address == 0x1f3e0);
    const auto held = advance_deuteros_amiga_news_wait_input_after_text(mode, label, std::nullopt,
        stream.checkpoint.host_event_count, next);
    if (!held.accepted) throw std::runtime_error("Deuteros News input fixture: " + held.error);
    if (held.waiting_for_release) {
        assert(next.apply({"test-news-packed-release", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
        assert(!advance_deuteros_amiga_news_wait_input_after_text(mode, label, held,
            stream.checkpoint.host_event_count, next).accepted);
        const auto released = advance_deuteros_amiga_news_wait_input_after_text(mode, label, held,
            stream.checkpoint.host_event_count + 1U, next);
        if (!released.accepted) throw std::runtime_error(released.error);
        assert(released.selector_resumed && released.stop_before_address == 0x223f0);
    }
}
