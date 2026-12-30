#pragma once

#include "engine/deuteros_amiga_post_timer_restore_tail_copy_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewReloadEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t disk_offset = 0, destination = 0, length = 0, request = 0;
    std::uint32_t call_address = 0, return_address = 0, stop_before_address = 0;
    std::int16_t vector = 0;
};

// $37f7a calls $37f9a. Prepare the two-block read and the first
// DoIO call. No Exec return is inferred at this boundary.
[[nodiscard]] inline DeuterosPostTimerViewReloadEon begin_deuteros_restored_view_reload(
    const DeuterosPostTimerRestoreTailCopyEon& copied, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerViewReloadEon out;
    if (!copied.accepted || !copied.eon_copied || copied.original_execution_observed || !copied.generation
        || copied.source != 0x13006 || copied.destination != 0x66000 || copied.byte_count != 0x9392
        || copied.stop_before_address != 0x37f7a || read(memory, 0x4, 4) == std::nullopt
        || !read(memory, 0x4, 4) || read(memory, 0x4, 4) == 0
        || read(memory, 0x206a0, 4) != 0x205e4
        || !matches(memory, 0x37f7a, 4, "9bc1029017a5be1211c89b3231c00b6ae0b79d964bcbbe19c17c3a63a9234930")
        || !matches(memory, 0x37f9a, 0x18, "ab8792575a991fe5c6129cfda31a8778629e09298de3a0f5570e8f59152b8c24")
        || !matches(memory, 0x37fb2, 0x38, "79264d28f5bba1c2850b8b2da2c198b00e51c5f039acced4b26a50ca2b3d1a08")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")) {
        out.error = "Restored view reload lacks its owned caller, request or source";
        return out;
    }
    const auto applied = memory.apply({"deuteros-restored-view-reload-" + std::to_string(copied.generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20600}, W::word, NativeRuntimeByteOrder::big_endian, 0x8003},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20608}, W::longword, NativeRuntimeByteOrder::big_endian, 0x600},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2060c}, W::longword, NativeRuntimeByteOrder::big_endian, 0x12800},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20610}, W::longword, NativeRuntimeByteOrder::big_endian, 0x2c00},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ef16}, W::word, NativeRuntimeByteOrder::big_endian, 10},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ef22}, W::longword, NativeRuntimeByteOrder::big_endian, 0x1ef48}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = copied.generation; out.disk_offset = 0x2c00; out.destination = 0x12800; out.length = 0x600;
    out.request = 0x1eefa; out.call_address = 0x37fca; out.return_address = 0x37fce; out.vector = -462;
    out.stop_before_address = out.call_address; out.accepted = true;
    return out;
}

} // namespace eon
