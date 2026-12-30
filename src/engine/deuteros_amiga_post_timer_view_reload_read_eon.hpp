#pragma once

#include "engine/deuteros_amiga_post_timer_view_reload_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewReloadReadEon {
    bool accepted = false, eon_read_completed = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t disk_offset = 0, destination = 0, length = 0, stop_before_address = 0;
};

// Eon's admitted read supplies the first $600-byte block. The following
// Exec calls at $37fd8 and $37fe6 remain explicit boundaries.
[[nodiscard]] inline DeuterosPostTimerViewReloadReadEon
read_deuteros_restored_view_first_block(const DeuterosPostTimerViewReloadEon& request,
    const DeuterosResearchMountedDiskEon& disk, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerViewReloadReadEon out;
    if (!request.accepted || request.original_execution_observed || !request.generation
        || request.disk_offset != 0x2c00 || request.destination != 0x12800 || request.length != 0x600
        || request.request != 0x1eefa || request.call_address != 0x37fca
        || request.return_address != 0x37fce || request.vector != -462 || request.stop_before_address != 0x37fca
        || read(memory, 0x20600, 2) != 0x8003 || read(memory, 0x20608, 4) != 0x600
        || read(memory, 0x2060c, 4) != 0x12800 || read(memory, 0x20610, 4) != 0x2c00
        || read(memory, 0x1ef16, 2) != 10 || read(memory, 0x1ef22, 4) != 0x1ef48
        || !matches(memory, 0x37fca, 0x24, "01980e830e9888c4af8c075c1352adf9e47a6eeb5db956a24a1921d155a769fe")) {
        out.error = "Restored view read lacks its owned request or source";
        return out;
    }
    const auto bytes = disk.range(0x2c00, 0x600);
    if (!bytes) { out.error = "Restored view disk block is unavailable"; return out; }
    NativeRuntimeEffectBatch effects{"deuteros-restored-view-first-block-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (std::uint32_t i = 0; i < bytes->size(); ++i)
        effects.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12800U + i},
            W::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[i]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = request.generation; out.disk_offset = request.disk_offset;
    out.destination = request.destination; out.length = request.length;
    out.stop_before_address = 0x37fd8; out.eon_read_completed = out.accepted = true;
    return out;
}

} // namespace eon
