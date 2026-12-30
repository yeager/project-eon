#pragma once

#include "engine/deuteros_amiga_post_timer_view_disk_block_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewInputSendEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, descriptor = 0, call_address = 0, return_address = 0, stop_before_address = 0;
    std::int16_t vector = 0;
};

// $37fb2 prepares input.device command 10 (remove handler), using
// the descriptor previously supplied to command 9. Stop at SendIO.
[[nodiscard]] inline DeuterosPostTimerViewInputSendEon begin_deuteros_restored_view_input_remove(
    const DeuterosPostTimerViewDiskBlockEon& block, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerViewInputSendEon out;
    const auto exec = read(memory, 4, 4);
    if (!block.accepted || !block.eon_read_completed || block.original_execution_observed || !block.generation
        || block.disk_offset != 0x2c00 || block.destination != 0x12800 || block.length != 0x600
        || block.stop_before_address != 0x37fb2 || !exec || !*exec
        || !matches(memory, 0x37fb2, 0x38, "79264d28f5bba1c2850b8b2da2c198b00e51c5f039acced4b26a50ca2b3d1a08")) {
        out.error = "Restored view input removal lacks its owned block or source";
        return out;
    }
    const auto applied = memory.apply({"deuteros-restored-view-input-remove-" + std::to_string(block.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ef16}, W::word, NativeRuntimeByteOrder::big_endian, 10},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ef22}, W::longword, NativeRuntimeByteOrder::big_endian, 0x1ef48}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = block.generation; out.request = 0x1eefa; out.descriptor = 0x1ef48;
    out.call_address = out.stop_before_address = 0x37fca; out.return_address = 0x37fce; out.vector = -462;
    out.accepted = true;
    return out;
}

} // namespace eon
