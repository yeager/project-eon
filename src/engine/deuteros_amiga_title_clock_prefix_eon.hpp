#pragma once

#include "engine/deuteros_amiga_title_vblank_counter_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"

namespace eon {

struct DeuterosAmigaTitleClockPrefixEonResult {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    bool wrapped = false, paused = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t ticks_before = 0, ticks_after = 0, date_before = 0, date_after = 0;
    std::uint32_t elapsed_before = 0, elapsed_after = 0, stop_before_address = 0;
    std::optional<std::uint16_t> vblank_color14;
};

// Project only the local $203a4..$203dc tail on a private candidate. The
// counter receipt alone does not attest execution of preceding VBL services.
// The caller must explicitly admit entry at $203a4; no automatic cadence.
[[nodiscard]] inline DeuterosAmigaTitleClockPrefixEonResult
advance_deuteros_amiga_title_clock_prefix(std::uint64_t generation, std::uint64_t pulse,
    const DeuterosAmigaTitleVblankCounterEonResult& counter, std::uint32_t entry_address,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTitleClockPrefixEonResult result;
    if (!generation || !pulse || entry_address != 0x203a4 || !counter.accepted
        || counter.after != counter.before + 4U || read(memory, 0x20284, 4) != counter.after
        || !matches(memory, 0x202ca, 0x12, "924393348337ef05a54474d5756a8dc41b5693995886447d3853f2a80207c9fe")
        || !matches(memory, 0x202dc, 6, "0e685145d296b2cce951a72f22cea65f37c290922b26d1670317aad3bad5a0ee")
        || !matches(memory, 0x203a4, 0x3a, "d5597f2b4aa76ea3d8877f30f1cafb188618ed1f9cc035d8adac4397065906f4")
        || !matches(memory, 0x79e86, 6, "4e9512400531f770e377d9bb2b0eac2c2e6c4823a37d5341ea3066e5eb71daaa")
        || !matches(memory, 0x79e1c, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x20584, 10, "39dd2d42d59abe72b525ae4e1c0c4a2fb99a9cdc029e163b2f505ee3608593ec")
        || read(memory, 0x202c8, 2) != 0) {
        result.error = "Deuteros clock prefix lacks its owned VBL tail or requires the active auxiliary service";
        return result;
    }
    const auto ticks = read(memory, 0x13788, 2), date = read(memory, 0x1378a, 4);
    const auto elapsed = read(memory, 0x40410, 4), pause = read(memory, 0x202c6, 1);
    if (!ticks || *ticks >= 200 || !date || !elapsed || !pause
        || !read(memory, 0x20290, 1) || !read(memory, 0x20291, 1)) {
        result.error = "Deuteros clock state is unowned or outside the bounded tick range";
        return result;
    }
    result.ticks_before = result.ticks_after = *ticks;
    result.date_before = result.date_after = *date;
    result.elapsed_before = result.elapsed_after = *elapsed;
    result.paused = *pause != 0;
    if (!result.paused) {
        result.elapsed_after += 4U;
        result.ticks_after += 4U;
        if (result.ticks_after >= 200U) {
            result.ticks_after -= 200U;
            result.date_after += 1U;
            result.wrapped = true;
        }
        NativeRuntimeEffectBatch effects{"deuteros-title-clock-prefix-" + std::to_string(generation)
            + "-" + std::to_string(pulse), true, {}};
        const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        add(0x40410, MemoryTransferElementWidth::longword, result.elapsed_after);
        add(0x13788, MemoryTransferElementWidth::word, result.ticks_after);
        if (result.wrapped) {
            add(0x1378a, MemoryTransferElementWidth::longword, result.date_after);
            add(0x20290, MemoryTransferElementWidth::byte, 1);
        }
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.generation = generation; result.pulse = pulse;
    result.stop_before_address = 0x203de;
    result.accepted = result.eon_applied = true;
    return result;
}

} // namespace eon
