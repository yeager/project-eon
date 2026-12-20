#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace eon {

// $201dc copies four consecutive words starting at $201c4, skipping
// the two coordinate words in the destination descriptor.
[[nodiscard]] inline std::optional<std::array<std::uint16_t, 4>>
deuteros_amiga_sprite_bound_words(std::span<const std::uint8_t> source) {
    if (source.size() != 8) return std::nullopt;
    std::array<std::uint16_t, 4> words{};
    for (std::size_t i = 0; i < words.size(); ++i)
        words[i] = static_cast<std::uint16_t>((std::uint16_t{source[2 * i]} << 8U)
            | source[2 * i + 1]);
    return words;
}

class DeuterosAmigaGraphicsEonCompatibilityService;

struct DeuterosAmigaResponseQueueCallEvidence {
    std::uint64_t generation = 0;
    std::uint64_t trace_sequence = 0;
    std::uint32_t call_address = 0;
    std::uint32_t call_target = 0;
    std::uint32_t return_address = 0;
    std::string caller_sha256;
};

enum class DeuterosAmigaResponseQueueEonDisposition : std::uint8_t {
    returned_empty,
    returned_byte,
};

struct DeuterosAmigaResponseQueueEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t last_trace_sequence = 0;
    std::uint32_t last_call_address = 0;
    std::uint32_t last_return_address = 0;
    std::uint32_t helper_entry_address = 0x1f238;
    std::uint32_t pending_word_address = 0x1eed6;
    std::uint32_t byte_region_address = 0x1eec0;
    std::uint64_t consumed_count = 0;
    std::uint64_t empty_count = 0;
    std::uint32_t title_loop_next_call_address = 0x40638;
    std::uint32_t title_loop_next_address = 0x40638;
    std::uint16_t title_loop_state_word = 0;
    std::uint64_t title_loop_custom_write_count = 0;
    // Eon's SDL-facing shadow for the recovered COLOR00 write at $dff180.
    // The chip address is deliberately not materialized in runtime RAM.
    std::optional<std::uint16_t> eon_color00_rgb4;
    bool title_loop_stopped_at_outer_boundary = false;
    std::uint32_t outer_helper_next_address = 0;
    std::uint32_t outer_indirect_target = 0;
    std::uint32_t outer_indirect_return_address = 0;
    std::uint32_t outer_nested_return_address = 0;
    std::uint32_t outer_a6 = 0;
    std::uint32_t outer_a0 = 0;
    std::uint32_t outer_a1 = 0;
    std::optional<std::uint32_t> outer_a2;
    std::optional<std::uint32_t> outer_library_base;
    std::uint32_t outer_library_call_address = 0;
    bool outer_change_sprite_prefix_applied = false;
    bool outer_positive_step_completed = false;
    bool outer_final_change_sprite_completed = false;
    std::optional<std::uint32_t> outer_return_word_pointer;
    std::optional<std::uint16_t> outer_return_word;
    bool outer_return_bit_set = false;
    bool outer_indirect_return_completed = false;
    std::optional<std::uint32_t> outer_dispatch_target;
    std::optional<std::uint8_t> outer_dispatch_opcode;
    std::optional<std::uint32_t> outer_dispatch_next_helper;
    std::string outer_dispatch_stream_sha256;
    std::string outer_dispatch_interpreter_sha256;
    std::optional<std::array<std::uint16_t, 2>> outer_selected_position;
    std::optional<std::uint32_t> outer_move_library_base;
    std::uint16_t outer_move_d0 = 0;
    std::uint16_t outer_move_d1 = 0;
};

struct DeuterosAmigaResponseQueueEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaResponseQueueEonCheckpoint checkpoint;
    DeuterosAmigaResponseQueueEonDisposition disposition =
        DeuterosAmigaResponseQueueEonDisposition::returned_empty;
    // The local helper's callers consume the low byte of D0.
    std::uint8_t response_low_byte = 0;
    std::uint16_t pending_count_before = 0;
    std::uint16_t pending_count_after = 0;
    std::uint32_t return_address = 0;
    std::optional<DeuterosAmigaTitleZeroResponseLoopStep> title_loop_step;
};

// Eon-owned execution of the locally hash-bound queue helper. Every call must
// carry evidence for one of the three exact original callsites; this service
// does not dispatch automatically from SDL events or claim original execution.
class DeuterosAmigaResponseQueueEonCompatibilityService {
public:
    static constexpr std::string_view helper_sha256 =
        "ed2794b7bb16f17ca9690b367c9465c75ff52838356bf6b46d9744cb16da1054";
    static constexpr std::string_view caller_sha256 =
        "88e2b3531aa5cb582d1ed1a672f9a524c89cbdf572c7a7d77c8cc7f4e6db695d";

    DeuterosAmigaResponseQueueEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitleResponseQueueProfile& profile);

    [[nodiscard]] DeuterosAmigaResponseQueueEonResult consume(
        const DeuterosAmigaResponseQueueCallEvidence& call,
        NativeRuntimeMemory& memory);
    [[nodiscard]] DeuterosAmigaResponseQueueEonResult consume_title_loop_step(
        std::uint64_t trace_sequence,
        std::span<const std::uint8_t> original_stage_bytes,
        std::uint32_t stage_destination,
        NativeRuntimeMemory& memory,
        DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr);
    [[nodiscard]] const DeuterosAmigaResponseQueueEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    [[nodiscard]] DeuterosAmigaResponseQueueEonResult reject(std::string message) const;
    DeuterosAmigaResponseQueueEonCheckpoint checkpoint_;
};

} // namespace eon
