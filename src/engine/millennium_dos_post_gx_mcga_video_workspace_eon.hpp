#pragma once

#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "engine/millennium_dos_paragraph_arena.hpp"
#include <array>

namespace eon {
struct MillenniumDosPostGxMcgaVideoWorkspace {
    std::uint64_t generation = 0;
    std::uint16_t driver_segment = 0, workspace_sp = 0, aligned_length = 0, scratch_segment = 0, game_segment = 0;
    std::uint16_t source_segment = 0, source_offset = 0, bx = 0;
    std::uint16_t next_address = 0xb9c;
    std::uint8_t accumulation_bh = 0, accumulation_ah = 0;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxMcgaInterruptReturn;

// Eon-only symbolic stack. Saved registers and FLAGS have identities and
// positions, but no asserted historical values or physical memory bytes.
class MillenniumDosPostGxMcgaInterruptFrame final {
public:
    [[nodiscard]] std::uint64_t generation() const { return generation_; }
    [[nodiscard]] std::uint16_t stack_segment() const { return stack_segment_; }
private:
    MillenniumDosPostGxMcgaInterruptFrame() = default;
    std::uint64_t generation_ = 0;
    std::uint16_t stack_segment_ = 0, game_segment_ = 0, driver_segment_ = 0;
    std::uint16_t next_address_ = 0x12;
    friend MillenniumDosPostGxMcgaInterruptFrame prepare_millennium_dos_post_gx_mcga_interrupt_frame(
        std::span<const std::uint8_t>, std::span<const std::uint8_t>,
        const MillenniumDosPostGxMcgaVideoWorkspace&, const MillenniumDosParagraphAllocation&,
        const NativeRuntimeMemory&);
    friend struct MillenniumDosPostGxMcgaInterruptReturn;
    friend MillenniumDosPostGxMcgaInterruptReturn return_millennium_dos_post_gx_mcga_interrupt(
        const MillenniumDosPostGxMcgaInterruptFrame&, const MillenniumDosPostGxMcgaVideoWorkspace&,
        const NativeRuntimeMemory&);
};

struct MillenniumDosPostGxMcgaInterruptReturn {
    MillenniumDosPostGxMcgaVideoWorkspace checkpoint;
    NativeRuntimeEffectBatch effects;
    // The wrapper restores the five saved symbolic registers and IRET
    // restores symbolic FLAGS. No numeric register values are supplied.
    bool wrapper_registers_restored = false, flags_restored = false;
};

[[nodiscard]] MillenniumDosPostGxMcgaInterruptFrame prepare_millennium_dos_post_gx_mcga_interrupt_frame(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxMcgaVideoWorkspace& workspace, const MillenniumDosParagraphAllocation& scratch,
    const NativeRuntimeMemory& memory);

[[nodiscard]] MillenniumDosPostGxMcgaInterruptReturn return_millennium_dos_post_gx_mcga_interrupt(
    const MillenniumDosPostGxMcgaInterruptFrame& frame, const MillenniumDosPostGxMcgaVideoWorkspace& workspace,
    const NativeRuntimeMemory& memory);

// Restore the handler's saved SP. Stop before the near-call return unless
// its stack word is owned.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace return_millennium_dos_post_gx_mcga_handler(
    std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory);

// Consume the dispatcher CALL word owned by the workspace allocation.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace resume_millennium_dos_post_gx_mcga_dispatcher(
    std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory);

// Explicit Eon virtual VGA state for the default index-only DAC route.
struct MillenniumDosPostGxMcgaDacPolicy {
    std::uint64_t generation = 0;
    std::optional<std::uint8_t> index;
    bool pending = false;
    std::uint64_t last_retrace_tick = 0;
    std::array<bool, 256> black_entries{};
    [[nodiscard]] bool select_index(std::uint64_t owner, std::uint16_t instruction,
        std::uint16_t port, std::uint8_t value) {
        if (!owner || (generation && generation != owner) || instruction != 0xc07 || port != 0x3c8 || pending)
            return false;
        generation = owner;
        index = value;
        pending = true;
        return true;
    }
    [[nodiscard]] bool retrace(std::uint64_t owner, std::uint64_t tick) {
        if (!owner || owner != generation || !pending || !index || !tick || tick <= last_retrace_tick) return false;
        last_retrace_tick = tick;
        pending = false;
        return true;
    }
};

[[nodiscard]] bool apply_millennium_dos_post_gx_mcga_zero_dac(
    const MillenniumDosPostGxMcgaVideoWorkspace& workspace,
    const NativeRuntimeMemory& memory, MillenniumDosPostGxMcgaDacPolicy& policy);

// The default path emits a DAC index and waits for one owned retrace.
// Selection can be recorded before the next host tick.
[[nodiscard]] bool select_millennium_dos_post_gx_mcga_dac_index(
    const MillenniumDosPostGxMcgaVideoWorkspace& previous, MillenniumDosPostGxMcgaDacPolicy& policy);

// After the retrace, observe the zero saved counter and restore SP.
// No RGB data is emitted.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace resume_millennium_dos_post_gx_mcga_empty_dac(
    const MillenniumDosPostGxMcgaVideoWorkspace& previous, MillenniumDosPostGxMcgaDacPolicy& policy,
    std::uint64_t retrace_tick);

// Clear the two scratch rows on the non-null source path. The caller must
// supply the owned allocation used by the workspace and a clear direction flag.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace clear_millennium_dos_post_gx_mcga_workspace(
    std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory, bool direction_flag);

// Execute the bounded first accumulation pass, stopping before DAC I/O.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace accumulate_millennium_dos_post_gx_mcga_workspace(
    std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory);

// Default no-DAC-write branch only. Other palette paths require a VGA policy.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace finish_millennium_dos_post_gx_mcga_empty_dac(
    std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory);

// Translate the MCGA handler's stack allocation and descriptor loads only.
// The caller supplies an isolated Eon scratch allocation.
[[nodiscard]] MillenniumDosPostGxMcgaVideoWorkspace execute_millennium_dos_post_gx_mcga_video_workspace(
    std::span<const std::uint8_t> driver_bytes, const MillenniumDosPostGxFinalVideoReturnCheckpoint& previous,
    const MillenniumDosVideoDriverEonCheckpoint& driver, const MillenniumDosParagraphAllocation& scratch,
    const NativeRuntimeMemory& memory);
}
