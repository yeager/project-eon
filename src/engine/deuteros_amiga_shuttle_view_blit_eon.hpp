#pragma once

#include "engine/deuteros_amiga_shuttle_caller_return_eon.hpp"

namespace eon {

// An Eon scheduler supplies a sample at a virtual beam position. This is
// neither a VERTB interrupt bit nor a captured VBeamPos return.
struct DeuterosShuttleBeamSampleEon {
    std::uint64_t generation = 0, pulse = 0;
    std::uint16_t vertical_position = 0;
};

struct DeuterosShuttleViewBlitEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t source_bitmap = 0, destination_bitmap = 0;
    std::uint32_t copied_bytes = 0, stop_before_address = 0;
    bool eon_synchronous_copy = false, original_execution_observed = false;
};

// $2d4aa polls VBeamPos until its low byte is $d4. The following
// BltBitMap copies 240x120 bits from (0,0) to (64,23), then WaitBlit
// precedes RTS. This policy supports only the owned, nonoverlapping
// four-plane $c0 copy. No graphics library or hardware is executed.
[[nodiscard]] inline DeuterosShuttleViewBlitEon
advance_deuteros_shuttle_view_blit_eon(const DeuterosShuttleCallerReturnEon& caller,
    const DeuterosShuttleBeamSampleEon& beam, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosShuttleViewBlitEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (caller.next != 0x2d4aa || caller.return_address != 0x30586
        || !graphics.generation || beam.generation != graphics.generation || !beam.pulse
        || beam.vertical_position > 0x1ff || (beam.vertical_position & 0xffU) != 0xd4
        || !graphics.library_token || read(memory, 0x12fec, 4) != graphics.library_token
        || !matches(memory, 0x2d4aa, 0x4e, "4608068fd2a6c89bd67b8c7c6ece85a60e29479d676b1691dfe850fb0a2bba52")
        || !matches(memory, 0x30580, 6, "ab461d4e446ae07aa1ab607ec281f025698569e22cba6a032f80f21386e030b8"))
        return reject("Deuteros shuttle view lacks its owned caller or Eon beam sample");
    if (read(memory, 0x25670, 2) != 64 || read(memory, 0x25672, 2) != 120
        || read(memory, 0x25675, 1) != 4 || read(memory, 0x12e3a, 2) != 40
        || read(memory, 0x12e3c, 2) != 200 || read(memory, 0x12e3f, 1) != 4)
        return reject("Deuteros shuttle view bitmap geometry is unowned");
    std::array<std::uint32_t, 8> planes{};
    for (unsigned i = 0; i < planes.size(); ++i) {
        const auto header = i < 4 ? 0x25670U : 0x12e3aU;
        const auto size = i < 4 ? 7680U : 8000U;
        const auto plane = read(memory, header + 8U + (i % 4U) * 4U, 4);
        if (!plane || !*plane || (*plane & 1U) || *plane > 0x1000000U - size)
            return reject("Deuteros shuttle view plane is unowned");
        planes[i] = *plane;
        for (unsigned j = 0; j < i; ++j) {
            const auto prior_size = j < 4 ? 7680U : 8000U;
            if (*plane < planes[j] + prior_size && planes[j] < *plane + size)
                return reject("Deuteros shuttle view planes overlap");
        }
    }
    NativeRuntimeEffectBatch effects{"deuteros-shuttle-view-blit-" + std::to_string(beam.generation)
        + "-" + std::to_string(beam.pulse), true, {}};
    effects.effects.reserve(4U * 120U * 30U);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 120; ++row) {
            const auto bytes = memory.read_linear_range(planes[plane] + row * 64U, 30);
            if (!bytes) return reject("Deuteros shuttle view source bytes are unowned");
            const auto dest = planes[plane + 4] + (row + 23U) * 40U + 8U;
            for (unsigned col = 0; col < 30; ++col)
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, dest + col}, W::byte,
                    NativeRuntimeByteOrder::big_endian, (*bytes)[col]});
        }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = beam.generation;
    result.pulse = beam.pulse;
    result.source_bitmap = 0x25670;
    result.destination_bitmap = 0x12e3a;
    result.copied_bytes = 14400;
    result.stop_before_address = 0x30586;
    result.eon_synchronous_copy = result.accepted = true;
    return result;
}

} // namespace eon
