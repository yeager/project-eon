#pragma once

#include "engine/deuteros_amiga_post_timer_main_port_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainDeviceEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t device = 0, unit = 0, stop_before_address = 0;
};

// Eon's virtual trackdisk binding for the main-stage request. OpenDevice
// success is a local policy result. I/O and media reads remain separate.
// ADF $61ec/8 SHA-256 0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888
// ADF $61f4/$1a SHA-256 bfda28e892bb3b73da94085c75f1f1eb40a1c949eac14203a95136449b6fc826
[[nodiscard]] inline DeuterosPostTimerMainDeviceEon
advance_deuteros_post_timer_main_device(const DeuterosPostTimerMainPortEon& port,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainDeviceEon out;
    const auto exec = read(memory, 4, 4);
    const auto name = memory.read_linear_range(0x20982, 17);
    constexpr std::string_view expected = "trackdisk.device";
    if (!port.accepted || port.original_execution_observed || port.stop_before_address != 0x209f0
        || port.port != 0x20954 || port.request != 0x2091c || !exec || !*exec
        || (*exec & 1U) || *exec >= 0x1000000U || !name || (*name)[16] != 0
        || read(memory, 0x20976, 4) != port.request || read(memory, port.request + 14, 4) != port.port
        || !matches(memory, 0x209ec, 8, "0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888")
        || !matches(memory, 0x209f4, 0x1a, "bfda28e892bb3b73da94085c75f1f1eb40a1c949eac14203a95136449b6fc826")) {
        out.error = "Main OpenDevice lacks its owned request or caller"; return out;
    }
    for (std::size_t i = 0; i < expected.size(); ++i)
        if ((*name)[i] != static_cast<std::uint8_t>(expected[i])) {
            out.error = "Main OpenDevice name differs"; return out;
        }
    constexpr std::uint32_t device = 0x1200, unit = 0x1300;
    const auto applied = memory.apply({"deuteros-main-open-device-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, port.request + 20}, W::longword, NativeRuntimeByteOrder::big_endian, device},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, port.request + 24}, W::longword, NativeRuntimeByteOrder::big_endian, unit},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, port.request + 31}, W::byte, NativeRuntimeByteOrder::big_endian, 0},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, port.request + 48}, W::longword, NativeRuntimeByteOrder::big_endian, 0xffffffffU},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, port.request + 30}, W::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.device = device; out.unit = unit; out.stop_before_address = 0x217e4;
    out.accepted = true;
    return out;
}

} // namespace eon
