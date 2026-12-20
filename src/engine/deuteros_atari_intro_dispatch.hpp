#pragma once

#include "engine/deuteros_atari_intro_restore.hpp"

namespace eon {

// The vector value and callee return must be established by the caller.
struct DeuterosAtariIntroCallReturn {
    std::uint64_t generation = 0, vector_sequence = 0, return_sequence = 0;
    std::uint32_t vector_address = 0, vector_value = 0, called_target = 0;
    std::uint32_t return_relative_offset = 0;
    bool vector_read = false, returned = false;
};

struct DeuterosAtariIntroReadSetup {
    std::uint64_t generation, sequence;
    std::uint32_t d5, d6, d7, a6;
    std::uint32_t stop_before_relative_offset;
    bool eon_policy = true, original_execution_observed = false;
};

// Project the branch after the indirect call and register setup before the
// first stack push. This neither calls firmware nor supplies its effects.
[[nodiscard]] inline std::optional<DeuterosAtariIntroReadSetup>
project_deuteros_atari_intro_read_setup(std::span<const std::uint8_t> bytes,
    const DeuterosAtariRawRangeLoadPlan& plan, const DeuterosAtariIntroRestore& restore,
    const DeuterosAtariIntroCallReturn& call) {
    if (plan.source_offset != 0x55800 || plan.destination != 0xb000
        || plan.byte_count != 0x5e400 || bytes.size() != plan.byte_count
        || !restore.eon_policy || !restore.generation
        || restore.stop_before_relative_offset != 0x48a52
        || call.generation != restore.generation || call.vector_sequence <= restore.sequence
        || call.return_sequence <= call.vector_sequence || !call.vector_read || !call.returned
        || call.vector_address != 0x47a || !call.vector_value
        || call.vector_value > 0xfffffe || (call.vector_value & 1U)
        || call.called_target != call.vector_value || call.return_relative_offset != 0x48a54
        || to_hex(sha256(bytes.subspan(0x48a42, 0x10))) !=
            "b3015f1860be0018e63b65059a3c39f4abb8a72304793042d5dad1a29e285b68"
        || to_hex(sha256(bytes.subspan(0x48a52, 4))) !=
            "e9bcbb35c8f179981cf0d243684b1cc84af9396e873898796be05d656f41c610"
        || to_hex(sha256(bytes.subspan(0x48a68, 0xc))) !=
            "83d532428730b46895ab0e28df60e265c666819d32ddf89768ae06377ce4bb8e")
        return std::nullopt;
    return DeuterosAtariIntroReadSetup{call.generation, call.return_sequence,
        0, 2, 0, 0x70000, 0x48a74, true, false};
}

struct DeuterosAtariIntroStackRange {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t sp = 0, writable_begin = 0, writable_end = 0;
    bool writable = false;
};

struct DeuterosAtariIntroStackWrite {
    std::uint32_t address, value;
    std::uint8_t width;
};

struct DeuterosAtariIntroTrapSetup {
    std::uint64_t generation, sequence;
    std::uint32_t sp;
    // Ordered writes include the return-thread pushes, even where the later
    // argument pushes reuse those addresses. Values are 68000 big endian.
    std::array<DeuterosAtariIntroStackWrite, 16> writes;
    std::uint32_t stop_before_relative_offset;
    std::uint16_t trap, selector;
};

// Project the threaded RTS sequence and XBIOS argument pushes. The trap
// itself, exception frame, disk read and returned D0 remain unmodeled.
[[nodiscard]] inline std::optional<DeuterosAtariIntroTrapSetup>
project_deuteros_atari_intro_trap_setup(std::span<const std::uint8_t> bytes,
    const DeuterosAtariRawRangeLoadPlan& plan, const DeuterosAtariIntroReadSetup& setup,
    const DeuterosAtariIntroStackRange& stack) {
    if (plan.source_offset != 0x55800 || plan.destination != 0xb000
        || plan.byte_count != 0x5e400 || bytes.size() != plan.byte_count
        || !setup.eon_policy || !setup.generation || setup.d5 != 0 || setup.d6 != 2
        || setup.d7 != 0 || setup.a6 != 0x70000 || setup.stop_before_relative_offset != 0x48a74
        || stack.generation != setup.generation || stack.sequence <= setup.sequence
        || !stack.writable || (stack.sp & 1U) || stack.sp < 32 || stack.sp > 0x1000000
        || stack.writable_begin > stack.sp - 32 || stack.writable_end < stack.sp
        || stack.writable_end > 0x1000000
        || to_hex(sha256(bytes.subspan(0x48a74, 0x3e))) !=
            "e27720cd141c44b3666c56ac96f415626184cd25f6cf37065b1783970d7fd2dd")
        return std::nullopt;
    DeuterosAtariIntroTrapSetup result{stack.generation, stack.sequence, stack.sp, {}, 0x48ab2, 14, 8};
    std::size_t index = 0;
    const auto push = [&](std::uint32_t value, std::uint8_t width) {
        result.sp -= width;
        result.writes[index++] = {result.sp, value, width};
    };
    push(setup.a6, 4);
    for (const auto relative : {0x48a9cU, 0x48a92U, 0x48a94U, 0x48a96U,
                                 0x48a98U, 0x48a9aU, 0x48a9aU})
        push(static_cast<std::uint32_t>(plan.destination) + relative, 4);
    // Seven RTS operations consume the seven code addresses above.
    result.sp += 28;
    push(9, 2);
    push(setup.d7, 2);
    push(setup.d6, 2);
    push(1, 2);
    push(0, 2);
    push(0, 4);
    push(setup.a6, 4);
    push(8, 2);
    return result;
}

struct DeuterosAtariIntroTrapReturn {
    std::uint64_t generation = 0, sequence = 0;
    std::uint16_t trap = 0, selector = 0, result_word = 0;
    std::uint32_t sp = 0, a6 = 0;
    std::uint16_t d5 = 0, d6 = 0;
    bool returned = false;
};

struct DeuterosAtariIntroReadBranch {
    std::uint64_t generation, sequence;
    std::uint32_t sp, a6;
    std::uint16_t d5, d6;
    std::uint32_t next_relative_offset;
    bool error_branch;
};

// Project the caller's stack cleanup and signed-word branch only. The
// supplied result is not a disk read or evidence of an original TOS return.
[[nodiscard]] inline std::optional<DeuterosAtariIntroReadBranch>
project_deuteros_atari_intro_read_branch(std::span<const std::uint8_t> bytes,
    const DeuterosAtariRawRangeLoadPlan& plan, const DeuterosAtariIntroTrapSetup& setup,
    const DeuterosAtariIntroTrapReturn& receipt) {
    if (plan.source_offset != 0x55800 || plan.destination != 0xb000
        || plan.byte_count != 0x5e400 || bytes.size() != plan.byte_count
        || !setup.generation || setup.trap != 14 || setup.selector != 8
        || setup.stop_before_relative_offset != 0x48ab2 || setup.sp > 0xffffe8
        || (setup.sp & 1U) || receipt.generation != setup.generation
        || receipt.sequence <= setup.sequence || !receipt.returned
        || receipt.trap != setup.trap || receipt.selector != setup.selector
        || receipt.sp != setup.sp || receipt.a6 != 0x70000 || receipt.d5 != 0 || receipt.d6 != 2
        || to_hex(sha256(bytes.subspan(0x48ab2, 0xa))) !=
            "96fc2381e0d334fa902bb8253849cd2ab1e0c9d515a3faa03d82f8d6c977b88a"
        || to_hex(sha256(bytes.subspan(0x48abc, 0xc))) !=
            "5160e369975cb6f29888ad1040909e75b9c28dcd573fc83feb78191d07187c88")
        return std::nullopt;
    const bool error = (receipt.result_word & 0x8000U) != 0;
    // The receipt preserves D5=0, D6=2, A6=$70000. DBRA decrements
    // the low word and falls through when its original value was zero.
    if (error)
        return DeuterosAtariIntroReadBranch{receipt.generation, receipt.sequence,
            setup.sp + 20, 0x70000, 0, 2, 0x48ade, true};
    return DeuterosAtariIntroReadBranch{receipt.generation, receipt.sequence,
        setup.sp + 20, 0x71200, 0xffff, 3, 0x48ac8, false};
}

} // namespace eon
