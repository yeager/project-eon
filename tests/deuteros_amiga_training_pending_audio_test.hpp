#pragma once

#include "engine/deuteros_amiga_training_pending_audio_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_training_pending_audio(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto put = [](NativeRuntimeMemory& mem, const std::string& id, std::uint32_t at, W width, std::uint32_t value) {
        assert(mem.apply({id, true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    put(memory, "pending-audio-gate", 0x3f752, W::byte, 0);
    put(memory, "pending-audio-flags", 0x3f7be, W::word, 1);
    for (unsigned i = 0; i < 14; ++i) put(memory, "pending-audio-row-" + std::to_string(i), 0x3fae0U + i, W::byte, i + 1U);
    DeuterosAmigaReleasedTrainingCallEon call;
    call.accepted = true; call.generation = 1; call.host_event_count = 4; call.stop_before_address = 0x23ca8;
    call.button.generation = 1; call.button.host_event_count = 3; call.button.eon_applied = true;
    call.button.initial_time_called = true; call.button.phase = DeuterosAmigaActionButtonPhase::waiting_release;
    call.button.stop_before_address = 0x23f96; call.button.input_word = 1;
    call.event.kind = DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up; call.event.mouse_button = 1;
    call.device.accepted = true; call.device.disposition = DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state;
    call.device.checkpoint.generation = 1; call.device.checkpoint.host_event_count = 4; call.device.checkpoint.last_event_code = 0xe8;
    assert(deuteros_released_training_call_valid(call));
    auto gated = memory;
    put(gated, "pending-audio-disabled", 0x3f752, W::byte, 1);
    const auto gated_revision = gated.revision();
    assert(advance_deuteros_amiga_training_pending_audio(call, gated) && gated.revision() == gated_revision);
    auto indirect = memory;
    put(indirect, "pending-audio-indirect-tag", 0x3fae0, W::longword, 0x80000000U);
    put(indirect, "pending-audio-indirect-pointer", 0x3fae4, W::longword, 0x50000);
    for (unsigned i = 0; i < 14; ++i) put(indirect, "pending-audio-indirect-row-" + std::to_string(i), 0x50000U + i, W::byte, 20U + i);
    auto overlapping = indirect;
    put(overlapping, "pending-audio-overlap", 0x3fae4, W::longword, 0x3f7de);
    const auto overlap_revision = overlapping.revision();
    assert(!advance_deuteros_amiga_training_pending_audio(call, overlapping) && overlapping.revision() == overlap_revision);
    auto forged = call; forged.event.repeated = true;
    const auto original_revision = memory.revision();
    assert(!advance_deuteros_amiga_training_pending_audio(forged, memory) && memory.revision() == original_revision);
    assert(advance_deuteros_amiga_training_pending_audio(call, memory) && read(memory, 0x3f7be, 2) == 13);
    assert(memory.read_linear_range(0x3f7de, 14) == memory.read_linear_range(0x3fae0, 14));
    assert(memory.read_linear_range(0x3f7ec, 14) == memory.read_linear_range(0x3fae0, 14));
    assert(advance_deuteros_amiga_training_pending_audio(call, indirect) && read(indirect, 0x3f7be, 2) == 13);
    assert(indirect.read_linear_range(0x3f7de, 14) == indirect.read_linear_range(0x50000, 14));
    assert(indirect.read_linear_range(0x3f7ec, 14) == indirect.read_linear_range(0x50000, 14));
}
} // namespace eon::test
