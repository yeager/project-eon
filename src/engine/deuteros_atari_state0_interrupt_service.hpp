#pragma once

#include "engine/deuteros_atari_state0_initial_dispatch.hpp"

#include <array>

namespace eon {

// Eon-owned virtual state. These fields never address host vectors or
// hardware. Keyboard-controller readiness is supplied by the device owner.
struct DeuterosAtariVirtualInterruptMemory {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t vector_118 = 0;
    std::uint32_t saved_vector_13556 = 0;
    std::uint16_t mode_13562 = 0;
    std::uint8_t active_13560 = 0;
    std::uint16_t callback_sr = 0;
    std::array<std::uint8_t, 2> keyboard_commands{};
};

struct DeuterosAtariVirtualInterruptReceipt {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t installed_vector = 0;
};

// The source installs a keyboard interrupt in a Supexec callback.
// Commit the bounded virtual effects only when both controller writes
// can complete. The caller retains ownership of interrupt delivery.
[[nodiscard]] inline std::optional<DeuterosAtariVirtualInterruptReceipt>
advance_deuteros_atari_state0_interrupt_service(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InterruptTrap& trap,
    DeuterosAtariVirtualInterruptMemory& memory,
    const bool allow_virtual_supexec, const std::array<bool, 2> controller_ready) {
    if (!trap.generation || memory.generation != trap.generation
        || memory.sequence == UINT64_MAX || !allow_virtual_supexec
        || !controller_ready[0] || !controller_ready[1]
        || trap.interrupt_callback != 0x13758 || trap.stop_before_address != 0x13732
        || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto anchor = [&](const std::size_t offset, const std::size_t size, const char* hash) {
        return to_hex(sha256(loaded.subspan(offset, size))) == hash;
    };
    if (!anchor(0x51c, 0x22, "ed90da1be4093e06b4fcb795dbaf543970f36fbb2da78c02f233bbd046c83b33")
        || !anchor(0x558, 0x30, "48715cf4bd59484e3d0f38be2dbcbef13c3080a7fb73dd1b7cfc50b0176270f2")
        || !anchor(0x504, 0x18, "eb0ec4c4c819028c7f5c02882186c5089af258004952accd26e4cde8e1e9b284")
        || !anchor(0x3a6, 0x1e, "4b4d55cff70dbb7f2b815c1eb49ddddcdb5b12cd7e040e7ac74b27914ea1d128"))
        return std::nullopt;
    auto next = memory;
    next.mode_13562 = 3;
    next.callback_sr = 0x2700;
    next.keyboard_commands = {0x80, 0x01};
    next.saved_vector_13556 = next.vector_118;
    next.vector_118 = 0x135a6;
    next.active_13560 = 0xff;
    ++next.sequence;
    memory = next;
    return DeuterosAtariVirtualInterruptReceipt{next.generation, next.sequence, next.vector_118};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0InitialDispatch>
advance_deuteros_atari_state0_initial_dispatch(
    const std::span<const std::uint8_t> loaded, const std::span<const std::uint8_t> disk,
    const DeuterosAtariState0GameEntry& entry, const DeuterosAtariState0InterruptTrap& trap,
    const DeuterosAtariVirtualInterruptReceipt& receipt, const std::uint16_t input_status) {
    if (!receipt.sequence || receipt.generation != trap.generation
        || receipt.installed_vector != 0x135a6) return std::nullopt;
    return advance_deuteros_atari_state0_initial_dispatch(loaded, disk, entry, trap, true, input_status);
}

} // namespace eon
