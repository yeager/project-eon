#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_load_request_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapLoadReturnEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t destination = 0, length = 0, stop_before_address = 0;
};

// Eon's admitted system disk supplies the fixed $20000 main-stage read.
// ADF $5800/0x4200 SHA-256 a82c0d6a12e156e0832d632a6c40dd58713a00b611dbcba7289aa16b0969a0a6.
// ADF $2ed2/0x1c SHA-256 fcced31af5da77db7093f65af1c64594ec71dfd0a2d8cebcd1254e2ea51ac99f.
// The title load remains separate. No original DoIO result is claimed.
[[nodiscard]] inline DeuterosPostTimerBootstrapLoadReturnEon
complete_deuteros_post_timer_bootstrap_main_load(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapLoadRequestEon& load, const DeuterosResearchMountedDiskEon& disk,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerBootstrapLoadReturnEon out;
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !load.accepted
        || load.generation != handoff.generation || load.stop_before_address != 0x12ad2
        || load.request != 0x12826 || load.destination != 0x20000 || load.length != 0x4200
        || load.disk_offset != 0x5800 || read(memory, 0x12822, 4) != load.request
        || read(memory, load.request + 28, 2) != 0x8002 || read(memory, load.request + 30, 1) != 0
        || read(memory, load.request + 36, 4) != load.length
        || read(memory, load.request + 40, 4) != load.destination
        || read(memory, load.request + 44, 4) != load.disk_offset
        || !matches(memory, 0x12ad2, 0x1c, "fcced31af5da77db7093f65af1c64594ec71dfd0a2d8cebcd1254e2ea51ac99f")) {
        out.error = "Bootstrap main load lacks its owned request or source"; return out;
    }
    const auto bytes = disk.range(load.disk_offset, load.length);
    if (!bytes || to_hex(sha256(*bytes)) !=
        "a82c0d6a12e156e0832d632a6c40dd58713a00b611dbcba7289aa16b0969a0a6") {
        out.error = "Bootstrap main load media differs"; return out;
    }
    NativeRuntimeEffectBatch effects{"deuteros-post-timer-main-load-" + std::to_string(handoff.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    effects.effects.reserve(bytes->size() + 3);
    for (std::uint32_t i = 0; i < bytes->size(); ++i)
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, load.destination + i}, W::byte,
            NativeRuntimeByteOrder::big_endian, (*bytes)[i]});
    const auto add = [&effects](std::uint32_t address, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(load.request + 36, W::longword, 0);
    add(load.request + 28, W::word, 9);
    add(load.request + 30, W::byte, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = handoff.generation; out.destination = load.destination; out.length = load.length;
    out.stop_before_address = 0x12aee; out.accepted = true;
    return out;
}

} // namespace eon
