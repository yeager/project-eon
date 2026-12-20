#pragma once

#include "engine/deuteros_amiga_title_clock_mode_eon.hpp"

namespace eon {

// Stage the audio DMA mask before the first custom-chip write at $3fdd0.
[[nodiscard]] inline std::uint32_t
advance_deuteros_amiga_title_clock_audio_prepare(const DeuterosAmigaTitleClockStatusEonResult& status,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!matches(memory, 0x3fdb6, 26, "4fca68e8cdc47219373ee9c4f29e78013a00e51611ed19edfb1a15d605b0028d")
        || !read(memory, 0x3f7be, 2) || !read(memory, 0x3f7c0, 2)) return 0x3fdb6;
    const auto applied = memory.apply({"deuteros-clock-audio-prepare-" + std::to_string(status.generation)
        + "-" + std::to_string(status.pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7c0},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}});
    // The following DMA and AUDx register writes require an owned Paula
    // register state even when all descriptor controls are zero.
    return applied.accepted ? 0x3fdd0U : 0x3fdb6U;
}

// On an update tick, four zero channel entries skip the per-channel
// descriptor writes. The index still advances modulo 64.
[[nodiscard]] inline std::uint32_t
advance_deuteros_amiga_title_clock_empty_channels(const DeuterosAmigaTitleClockStatusEonResult& status,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!matches(memory, 0x3fd3c, 122, "f0088af98cbfdf92d6d8fcf7fcf10608a38c01203b36eb2a924621cd7b37da9d"))
        return 0x3fd3c;
    const auto index = read(memory, 0x3fd12, 2), table = read(memory, 0x3fd1a, 4);
    if (!index || !table || *index >= 64U || *table > 0xffffffU - 0xc3U) return 0x3fd3c;
    for (unsigned channel = 0; channel < 4; ++channel) {
        const auto entry = read(memory, *table + channel * 0x40U + *index, 1);
        if (!entry || *entry) return 0x3fd3c;
    }
    const auto applied = memory.apply({"deuteros-clock-empty-channels-" + std::to_string(status.generation)
        + "-" + std::to_string(status.pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3fd12},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, (*index + 1U) & 63U}}});
    return applied.accepted ? advance_deuteros_amiga_title_clock_audio_prepare(status, memory) : 0x3fd3cU;
}

// $3fdac selects the hardware audio service. Only its local countdown
// prefix is admitted here, before any custom-chip register access.
[[nodiscard]] inline std::uint32_t
advance_deuteros_amiga_title_clock_audio_prefix(const DeuterosAmigaTitleClockStatusEonResult& status,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!matches(memory, 0x3fdac, 10, "5c7f4fc9d5a388618bae46fe29febf163fb08823fbbd31ae8035248e0dd49980"))
        return 0x20472;
    const auto active = read(memory, 0x3fd10, 1);
    if (!active) return 0x20472;
    if (!*active) return advance_deuteros_amiga_title_clock_audio_prepare(status, memory);
    if (!matches(memory, 0x3fd22, 18, "0a3e9ccb38847ea31eb3be2415093177154b6f3ad225a240bcccd73d60a7c2a0"))
        return 0x3fd22;
    const auto count = read(memory, 0x3fd14, 1);
    if (!count) return 0x3fd22;
    const auto applied = memory.apply({"deuteros-clock-audio-prefix-" + std::to_string(status.generation)
        + "-" + std::to_string(status.pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3fd14},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *count ? *count - 1U : 7U}}});
    if (!applied.accepted) return 0x3fd22;
    return *count ? advance_deuteros_amiga_title_clock_audio_prepare(status, memory)
        : advance_deuteros_amiga_title_clock_empty_channels(status, memory);
}

// The mode-15 service can return immediately while its byte countdown
// is nonzero. Its zero case enters a separate graphics/audio sequence.
[[nodiscard]] inline std::optional<std::uint32_t>
advance_deuteros_amiga_title_clock_service(const DeuterosAmigaTitleClockStatusEonResult& status,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto call = deuteros_amiga_title_clock_mode_call(status, memory);
    if (!call) return std::nullopt;
    if (*call == 0x20472U) return advance_deuteros_amiga_title_clock_audio_prefix(status, memory);
    if (!matches(memory, 0x40358, 0x1a, "b2b6c5c9fecd347e86d7bd350b9bfbe7046a96088332ec5ee3106af6c29dd356"))
        return call;
    const auto count = read(memory, 0x40357, 1);
    if (!count) return call;
    const auto next = *count ? *count - 1U : 2U;
    const auto applied = memory.apply({"deuteros-clock-mode-service-" + std::to_string(status.generation)
        + "-" + std::to_string(status.pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40357},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, next}}});
    if (!applied.accepted) return call;
    // Nonzero countdown returns to the caller, which immediately calls
    // $3fdac. The zero case continues into the separate service at $40372.
    return *count ? advance_deuteros_amiga_title_clock_audio_prefix(status, memory) : 0x40372U;
}

} // namespace eon
