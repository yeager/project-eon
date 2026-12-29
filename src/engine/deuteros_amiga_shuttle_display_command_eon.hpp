#pragma once

#include "engine/deuteros_amiga_shuttle_outer_loop_eon.hpp"

namespace eon {

struct DeuterosShuttleDisplayCommandEon {
    std::uint32_t cursor=0, stop_before=0;
};

// The nonzero display branch calls $1f9a4 with an inline position
// and two colour selections. Stop at the next numeric service.
[[nodiscard]] inline std::optional<DeuterosShuttleDisplayCommandEon>
advance_deuteros_shuttle_display_command_eon(const DeuterosShuttleInputReturnEon& previous,
    NativeRuntimeMemory& memory, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W=MemoryTransferElementWidth;
    if (identity.empty() || !previous.accepted || !previous.generation || !previous.event_count
        || previous.stop_before!=0x405d0 || previous.waiting_for_release || previous.graphics_pending
        || !read(memory,0x1bf36,1).value_or(0) || read(memory,0x1f98e,1)!=0
        || !matches(memory,0x405d0,14,"b8b86022e5ca4f48098f556d275e94754d4115eab4e542d676876c480c98d9f4")
        || !matches(memory,0x1f9a4,10,"47c80d7f0b7e2c4c53f91535f4ce6e090af48b681db25bfc9209676ce78bceed")
        || !matches(memory,0x1fa06,0x24,"70d0407f43cf7875a3d133f8bb1323a68d10e9a4de2a2e4be6a1dcbc98812f5e")
        || !matches(memory,0x1fa28,0x18,"14e9bf7d7420ba62ce032d75c1bea21f22679de9f2c41a0c4577307a0bce7ec3")
        || !matches(memory,0x1fb00,0x3a,"617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory,0x1f9b8,0x18,"61d7011438a46797da9b11be261cd92749babaf898aeeee1ad47730c0ecd523b")
        || !matches(memory,0x1f9d2,0x1a,"f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3"))
        return std::nullopt;
    const auto display=read(memory,0x1f168,4);
    if (!display || static_cast<std::uint64_t>(*display)+0x7d00U>0x1000000U
        || (*display&0xffffU)+0x29aU>0xffffU
        || !memory.read_linear_range(*display+0x29aU,1)) return std::nullopt;
    const auto cursor=*display+0x29aU; // $04 * 4 * $28 + $1a
    const auto applied=memory.apply({identity,true,{
        {1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1f974},W::longword,
            NativeRuntimeByteOrder::big_endian,cursor},
        {2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1f96c},W::longword,
            NativeRuntimeByteOrder::big_endian,0x1f964},
        {3,{NativeRuntimeAddressSpace::linear,std::nullopt,0x1f970},W::longword,
            NativeRuntimeByteOrder::big_endian,0x1f8ec}}});
    if (!applied.accepted) return std::nullopt;
    return DeuterosShuttleDisplayCommandEon{cursor,0x405de};
}

} // namespace eon
