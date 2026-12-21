#pragma once

#include "data/sha256.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct DeuterosAtariState0GameEntry {
    std::uint64_t generation = 0;
    std::uint32_t entry = 0;
    std::uint32_t target = 0;
    std::uint32_t word_address = 0;
    std::uint16_t saved_d0_word = 0;
    std::uint32_t call_return = 0;
    std::uint32_t callback = 0;
    std::uint16_t xbios_selector = 0;
    std::uint32_t stack_before_trap = 0;
    std::uint32_t trap_address = 0;
};

// Project the state-0 entry only as far as the first separate XBIOS
// service. D0 and A7 must be supplied by the owning caller. The trap
// has not executed and no TOS return value or hardware state is inferred.
[[nodiscard]] inline std::optional<DeuterosAtariState0GameEntry>
project_deuteros_atari_state0_game_entry(
    const std::span<const std::uint8_t> loaded, const std::uint64_t generation,
    const std::uint16_t d0_word, const std::uint32_t stack) {
    if (!generation || stack < 10 || (stack & 1U) || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) !=
            "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto anchor = [&](const std::size_t offset, const std::size_t size,
                             const char* hash) {
        return offset <= loaded.size() && size <= loaded.size() - offset
            && to_hex(sha256(loaded.subspan(offset, size))) == hash;
    };
    if (!anchor(0, 6, "39db8f6d9743b6019e4ffee79ef2612d97329c256fa6f97cb91c80b8ec980314")
        || !anchor(0x67e, 12, "dffa959e4f6ae0488db4f7752dee6b2fa40852b475580712e267f251e1635a2a")
        || !anchor(0x260, 16, "b4a655f5a38d033a509ae65cbcd4deec5923824e58a999386ae1016ad892b62b"))
        return std::nullopt;
    // JMP $1387e; MOVE.W D0,$137ac; JSR $13460. The callee pushes
    // $134b4 and XBIOS selector $26 after the JSR return longword.
    return DeuterosAtariState0GameEntry{generation, 0x13200, 0x1387e,
        0x137ac, d0_word, 0x1388a, 0x134b4, 0x26, stack - 10, 0x1346a};
}

struct DeuterosAtariState0SupexecPolicy {
    std::uint64_t generation = 0;
    bool allow_virtual_supexec = false;
    std::uint16_t returned_sr = 0;
    std::uint32_t low_memory_25f4 = 0;
};

struct DeuterosAtariState0LineAEntry {
    std::uint64_t generation = 0;
    std::uint32_t saved_stack_address = 0;
    std::uint32_t saved_stack = 0;
    std::uint32_t application_stack = 0;
    std::uint32_t callback_slot = 0;
    std::uint32_t callback_value = 0;
    std::uint32_t saved_low_memory_value = 0;
    std::uint32_t stack_before_line_a = 0;
    std::uint32_t stop_before_address = 0;
    bool switched_to_user_stack = false;
    std::uint16_t resulting_sr = 0;
};

// An explicit Eon-owned Supexec policy may run the source's bounded
// 16-byte copy into a virtual vector buffer. No host vectors are touched.
// The supplied SR and low-memory longword belong to the virtual caller.
// Stop at the next separate Line-A service without predicting its result.
[[nodiscard]] inline std::optional<DeuterosAtariState0LineAEntry>
advance_deuteros_atari_state0_supexec(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0GameEntry& entry,
    const DeuterosAtariState0SupexecPolicy& policy,
    const std::span<std::uint8_t> virtual_vectors) {
    if (!policy.allow_virtual_supexec || policy.generation != entry.generation
        || entry.stack_before_trap > UINT32_MAX - 10 || virtual_vectors.size() != 16)
        return std::nullopt;
    const auto verified = project_deuteros_atari_state0_game_entry(loaded,
        entry.generation, entry.saved_d0_word, entry.stack_before_trap + 10);
    if (!verified || entry.entry != verified->entry || entry.target != verified->target
        || entry.word_address != verified->word_address || entry.call_return != verified->call_return
        || entry.callback != verified->callback || entry.xbios_selector != verified->xbios_selector
        || entry.trap_address != verified->trap_address)
        return std::nullopt;
    const auto anchor = [&](const std::size_t offset, const std::size_t size, const char* hash) {
        return to_hex(sha256(loaded.subspan(offset, size))) == hash;
    };
    if (!anchor(0x240, 16, "5f46e72404b42add3801a48c6cc7aff0c7bb28ed790c68efacd700d39d621f67")
        || !anchor(0x2b4, 24, "c1e7dff0f6174931431684aba6afb2283a898b84aaf881d5e8106e5a2e764cf5")
        || !anchor(0x68a, 0x34, "d6195674c1f5243f54d5575c754e11baa53a31f39de5059d59729429b022a15b")
        || !anchor(0x5e6, 0x26, "d3a46875486c68cc846a4c41e986fd93b113caf80c944dcd8d4b17592981768e"))
        return std::nullopt;
    std::copy_n(loaded.begin() + 0x240, 16, virtual_vectors.begin());
    return DeuterosAtariState0LineAEntry{entry.generation, 0x1387a,
        entry.stack_before_trap + 10, 0x13fb2, 0x1447c, 0x14b72,
        policy.low_memory_25f4, 0x13fae, 0x137f6,
        (policy.returned_sr & 0x2000U) != 0,
        static_cast<std::uint16_t>(policy.returned_sr & ~0x2000U)};
}

struct DeuterosAtariState0LineAReturn {
    std::uint64_t generation = 0;
    bool line_a_completed = false;
    std::span<const std::uint8_t> line_a_a0_memory;
};

struct DeuterosAtariState0ClockTrap {
    std::uint64_t generation = 0;
    std::uint32_t line_a_value_8 = 0;
    std::uint32_t line_a_value_12 = 0;
    std::uint32_t clock_callback = 0;
    std::uint32_t stack_before_trap = 0;
    std::uint32_t stop_before_address = 0;
};

// Line-A owns A0 and the memory it points at. Project the two source
// reads and the return to $138be up to the next Supexec trap.
[[nodiscard]] inline std::optional<DeuterosAtariState0ClockTrap>
advance_deuteros_atari_state0_line_a(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0LineAEntry& line_a,
    const DeuterosAtariState0LineAReturn& receipt) {
    if (!line_a.generation || receipt.generation != line_a.generation
        || !receipt.line_a_completed || receipt.line_a_a0_memory.size() < 16
        || line_a.stop_before_address != 0x137f6 || line_a.application_stack != 0x13fb2
        || line_a.stack_before_line_a != 0x13fae || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) !=
            "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto anchor = [&](const std::size_t offset, const std::size_t size, const char* hash) {
        return to_hex(sha256(loaded.subspan(offset, size))) == hash;
    };
    if (!anchor(0x600, 14, "547fd9e956a060ed896223d54c9dccf80002fe36f4e98097c3381fcc6f5c8f23")
        || !anchor(0x6be, 0x20, "cda757eefbc2d23ed0358cc7a45974fee7ab939daa00aba0b79d1c41d4f9c948")
        || !anchor(0x4338, 0x1c, "52df023721f35d9f806d8100de0f2d1f57d67e9a72a1243def9851ad25ecd3d4"))
        return std::nullopt;
    const auto read_long = [&](std::size_t at) {
        const auto m = receipt.line_a_a0_memory;
        return (static_cast<std::uint32_t>(m[at]) << 24U)
            | (static_cast<std::uint32_t>(m[at + 1]) << 16U)
            | (static_cast<std::uint32_t>(m[at + 2]) << 8U) | m[at + 3];
    };
    return DeuterosAtariState0ClockTrap{line_a.generation, read_long(8), read_long(12),
        0x17538, 0x13fa8, 0x1754e};
}

struct DeuterosAtariState0InterruptTrap {
    std::uint64_t generation = 0;
    std::uint32_t clock_value = 0;
    std::uint32_t clock_destination = 0;
    std::uint32_t interrupt_callback = 0;
    std::uint32_t stop_before_address = 0;
};

// A virtual clock service must explicitly complete the callback.
// The interrupt-installing Supexec is a distinct, still pending service.
[[nodiscard]] inline std::optional<DeuterosAtariState0InterruptTrap>
advance_deuteros_atari_state0_clock(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0ClockTrap& clock, const std::uint64_t generation,
    const bool clock_completed, const std::uint32_t clock_4ba) {
    if (!generation || generation != clock.generation || !clock_completed
        || clock.clock_callback != 0x17538 || clock.stack_before_trap != 0x13fa8
        || clock.stop_before_address != 0x1754e || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) !=
            "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x51c, 0x22))) !=
            "ed90da1be4093e06b4fcb795dbaf543970f36fbb2da78c02f233bbd046c83b33")
        return std::nullopt;
    return DeuterosAtariState0InterruptTrap{generation, clock_4ba, 0x16eea, 0x13758, 0x13732};
}

} // namespace eon
