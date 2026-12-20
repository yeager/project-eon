#include "engine/deuteros_amiga_response_queue_eon_compatibility_service.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace eon {
namespace {

[[nodiscard]] bool recognized_callsite(
    const DeuterosAmigaResponseQueueCallEvidence& call) {
    if (call.call_target != 0x1f238
        || call.caller_sha256
            != DeuterosAmigaResponseQueueEonCompatibilityService::caller_sha256) {
        return false;
    }
    return (call.call_address == 0x40638 && call.return_address == 0x4063e)
        || (call.call_address == 0x40662 && call.return_address == 0x40668)
        || (call.call_address == 0x407b4 && call.return_address == 0x407ba);
}

[[nodiscard]] std::uint16_t decode_word(const std::span<const std::uint8_t> bytes) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[0]) << 8U) | bytes[1]);
}

} // namespace

DeuterosAmigaResponseQueueEonCompatibilityService::
DeuterosAmigaResponseQueueEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitleResponseQueueProfile& profile) {
    if (generation == 0 || profile.entry_address != 0x1f230
        || profile.pending_word_address != 0x1eed6
        || profile.wait_branch_address != 0x1f230
        || profile.empty_branch_address != 0x1f258
        || profile.return_address != 0x1f258
        || profile.byte_region_address != 0x1eec0
        || profile.shift_initial_loop_counter != 0x13
        || profile.shift_byte_count != 20
        || profile.sha256 != helper_sha256) {
        throw std::invalid_argument("Unsupported Deuteros response queue helper profile");
    }
    checkpoint_.generation = generation;
}

DeuterosAmigaResponseQueueEonResult
DeuterosAmigaResponseQueueEonCompatibilityService::reject(std::string message) const {
    return {false, std::move(message), checkpoint_,
        DeuterosAmigaResponseQueueEonDisposition::returned_empty,
        0, 0, 0, 0, std::nullopt};
}

DeuterosAmigaResponseQueueEonResult
DeuterosAmigaResponseQueueEonCompatibilityService::consume(
    const DeuterosAmigaResponseQueueCallEvidence& call,
    NativeRuntimeMemory& memory) {
    if (call.generation != checkpoint_.generation || call.trace_sequence == 0
        || call.trace_sequence <= checkpoint_.last_trace_sequence
        || !recognized_callsite(call)) {
        return reject("Detached Deuteros response queue callsite evidence");
    }

    const auto pending_bytes = memory.read_linear_range(0x1eed6, 2);
    if (!pending_bytes) return reject("Deuteros response queue count is not owned");
    const auto pending = decode_word(*pending_bytes);

    auto next = checkpoint_;
    next.last_trace_sequence = call.trace_sequence;
    next.last_call_address = call.call_address;
    next.last_return_address = call.return_address;
    if (pending == 0) {
        ++next.empty_count;
        checkpoint_ = next;
        return {true, {}, checkpoint_,
            DeuterosAmigaResponseQueueEonDisposition::returned_empty,
            0, 0, 0, call.return_address, std::nullopt};
    }

    // `$1f238` reads byte zero into D0, copies bytes 1..20 down to 0..19,
    // decrements the pending word, and returns at the caller's exact RTS site.
    const auto queue = memory.read_linear_range(0x1eec0, 21);
    if (!queue) return reject("Deuteros response queue bytes are not owned");
    std::vector<NativeRuntimeWriteEffect> effects;
    effects.reserve(21);
    for (std::size_t i = 0; i < 20; ++i) {
        effects.push_back({i + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eec0U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
            (*queue)[i + 1U]});
    }
    effects.push_back({21,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eed6},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint16_t>(pending - 1U)});
    NativeRuntimeEffectBatch batch{
        "deuteros-amiga-response-queue-" + std::to_string(checkpoint_.generation)
            + "-" + std::to_string(call.trace_sequence),
        true, std::move(effects)};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);

    ++next.consumed_count;
    checkpoint_ = next;
    return {true, {}, checkpoint_,
        DeuterosAmigaResponseQueueEonDisposition::returned_byte,
        (*queue)[0], pending, static_cast<std::uint16_t>(pending - 1U),
        call.return_address, std::nullopt};
}

DeuterosAmigaResponseQueueEonResult
DeuterosAmigaResponseQueueEonCompatibilityService::consume_title_loop_step(
    const std::uint64_t trace_sequence,
    const std::span<const std::uint8_t> original_stage_bytes,
    const std::uint32_t stage_destination,
    NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics) {
    const auto reject_result = [&](const char* message) {
        return DeuterosAmigaResponseQueueEonResult{false, message, checkpoint_,
            DeuterosAmigaResponseQueueEonDisposition::returned_empty,
            0, 0, 0, 0, std::nullopt};
    };
    if (checkpoint_.title_loop_stopped_at_outer_boundary
        || (checkpoint_.title_loop_next_call_address != 0x40638
            && checkpoint_.title_loop_next_call_address != 0x40662)
        || trace_sequence == 0) {
        return reject_result("Deuteros title response loop is stopped at its next external boundary");
    }

    const auto pending_bytes = memory.read_linear_range(0x1eed6, 2);
    const auto response_bytes = memory.read_linear_range(0x1eec0, 1);
    if (!pending_bytes || !response_bytes)
        return reject_result("Deuteros title response loop queue is not owned");
    const auto pending = decode_word(*pending_bytes);
    if (pending == 0) return reject_result("Deuteros title response loop has no queued byte");
    const auto state_bytes = memory.read_linear_range(0x1bf36, 2);
    if (!state_bytes) return reject_result("Deuteros title response-loop state is not owned");
    const auto state_word = decode_word(*state_bytes);
    if (state_word != checkpoint_.title_loop_state_word)
        return reject_result("Deuteros title response-loop state changed outside its Eon path");

    DeuterosAmigaTitleZeroResponseLoopStep step;
    try {
        step = evaluate_deuteros_amiga_title_zero_response_loop_step(
            original_stage_bytes, stage_destination,
            checkpoint_.title_loop_next_call_address, state_word, (*response_bytes)[0]);
    } catch (const std::exception& error) {
        return reject_result(error.what());
    }

    const auto call_address = checkpoint_.title_loop_next_call_address;
    const DeuterosAmigaResponseQueueCallEvidence call{
        checkpoint_.generation, trace_sequence, call_address, 0x1f238,
        call_address + 6U, std::string(caller_sha256)};
    auto staged_memory = memory;
    auto staged_service = *this;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> staged_graphics;
    auto* const original_graphics = graphics;
    if (graphics) {
        staged_graphics = *graphics;
        graphics = &*staged_graphics;
    }
    auto consumed = staged_service.consume(call, staged_memory);
    if (!consumed.accepted
        || consumed.disposition != DeuterosAmigaResponseQueueEonDisposition::returned_byte
        || consumed.response_low_byte != (*response_bytes)[0]) {
        return reject_result(consumed.error.empty()
            ? "Deuteros title response queue did not return its peeked byte"
            : consumed.error.c_str());
    }

    std::vector<NativeRuntimeWriteEffect> effects;
    if (step.state_word_write) {
        effects.push_back({effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt,
                step.state_word_write->first},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            step.state_word_write->second});
    }
    if (!effects.empty()) {
        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-response-loop-" + std::to_string(checkpoint_.generation)
                + "-" + std::to_string(trace_sequence), true, std::move(effects)};
        const auto applied = staged_memory.apply(batch);
        if (!applied.accepted) return reject_result(applied.error.c_str());
    }

    staged_service.checkpoint_.title_loop_state_word = step.state_word_after;
    staged_service.checkpoint_.title_loop_next_call_address =
        step.next_address == 0x40662 ? 0x40662 : 0;
    staged_service.checkpoint_.title_loop_next_address = step.next_address;
    staged_service.checkpoint_.title_loop_stopped_at_outer_boundary =
        step.stopped_at_external_boundary;
    if (step.next_address == 0x40574) {
        staged_service.checkpoint_.outer_helper_next_address = 0x222c0;
        // The response evaluator has already validated the complete clean
        // stage and its $13000 destination. Decode only the bit-zero-clear
        // prefix of $222c0, stopping before either complex branch body.
        const auto matches = [&](const std::uint32_t address, const std::size_t count,
            const std::string_view hash) {
            return to_hex(sha256(original_stage_bytes.subspan(
                address - stage_destination, count))) == hash;
        };
        const auto input = staged_memory.read_linear_range(0x1ffd4, 2);
        if (input && ((*input)[1] & 1U) == 0
            && matches(0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
            && matches(0x222c0, 12, "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")
            && matches(0x223aa, 16, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
            const auto cleared = staged_memory.apply({
                "deuteros-amiga-outer-222c0-" + std::to_string(checkpoint_.generation)
                    + "-" + std::to_string(trace_sequence), true, {{1,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
                    MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, 0}}});
            if (cleared.accepted) {
                staged_service.checkpoint_.outer_helper_next_address =
                    ((*input)[1] & 2U) ? 0x223bcU : 0x223f0U;
                if (((*input)[1] & 2U)
                    && matches(0x223bc, 48,
                        "c262070934927dced361b0923bf0ab4c0f752af735f96af065874cd60f67908b")) {
                    // MOVE.W #0,$3f77c precedes the owned longword read.
                    const auto mode_cleared = staged_memory.apply({
                        "deuteros-amiga-outer-223bc-" + std::to_string(checkpoint_.generation)
                            + "-" + std::to_string(trace_sequence), true, {{1,
                            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
                            MemoryTransferElementWidth::word,
                            NativeRuntimeByteOrder::big_endian, 0}}});
                    if (mode_cleared.accepted) {
                        staged_service.checkpoint_.outer_helper_next_address = 0x223c4;
                        const auto pointer = staged_memory.read_linear_range(0x222a2, 4);
                        if (pointer) {
                            const auto value = (std::uint32_t{(*pointer)[0]} << 24U)
                                | (std::uint32_t{(*pointer)[1]} << 16U)
                                | (std::uint32_t{(*pointer)[2]} << 8U) | (*pointer)[3];
                            if (value) {
                                staged_service.checkpoint_.outer_helper_next_address = 0x223dc;
                                staged_service.checkpoint_.outer_indirect_target = value;
                                staged_service.checkpoint_.outer_indirect_return_address = 0x223de;
                            } else {
                                const auto fallback = staged_memory.apply({
                                    "deuteros-amiga-outer-223cc-"
                                        + std::to_string(checkpoint_.generation) + "-"
                                        + std::to_string(trace_sequence), true, {{1,
                                        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
                                        MemoryTransferElementWidth::byte,
                                        NativeRuntimeByteOrder::big_endian, 0}}});
                                if (fallback.accepted) {
                                    staged_service.checkpoint_.outer_helper_next_address = 0x223dc;
                                    staged_service.checkpoint_.outer_indirect_target = 0x36a8c;
                                    staged_service.checkpoint_.outer_indirect_return_address = 0x223de;
                                }
                            }
                            // Follow only the verified entry. Its first JSR
                            // reaches an unmodeled helper, so retain the owned
                            // return addresses without assuming either return.
                            if (staged_service.checkpoint_.outer_indirect_target == 0x36a8c
                                && matches(0x36a8c, 6,
                                    "993e00de8b7d14007b60389b355a3efae7fd892bdd21f9a1c3490b0899ad4bf1")) {
                                staged_service.checkpoint_.outer_helper_next_address = 0x201cc;
                                if (matches(0x201cc, 14,
                                    "f8c70902aa049bae2065377105f97ac7f95d894448d08f76a2593b40a18a194a")) {
                                    // LEA $201c4,A6; save A0 and A6 on the
                                    // stack. BSR pushes $201da before $200fa.
                                    staged_service.checkpoint_.outer_a6 = 0x201c4;
                                    staged_service.checkpoint_.outer_nested_return_address = 0x201da;
                                    staged_service.checkpoint_.outer_helper_next_address = 0x200fa;
                                    if (matches(0x200fa, 28,
                                        "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")) {
                                        auto& state = staged_service.checkpoint_;
                                        state.outer_a0 = 0x12e12;
                                        state.outer_a1 = 0x1ffda;
                                        const auto read_pointer = [&](const std::uint32_t address)
                                            -> std::optional<std::uint32_t> {
                                            const auto bytes = staged_memory.read_linear_range(address, 4);
                                            if (!bytes) return std::nullopt;
                                            return (std::uint32_t{(*bytes)[0]} << 24U)
                                                | (std::uint32_t{(*bytes)[1]} << 16U)
                                                | (std::uint32_t{(*bytes)[2]} << 8U) | (*bytes)[3];
                                        };
                                        state.outer_a2 = read_pointer(0x2008e);
                                        state.outer_helper_next_address = 0x20106;
                                        if (state.outer_a2) {
                                            state.outer_library_base = read_pointer(0x12fec);
                                            state.outer_helper_next_address = 0x2010c;
                                            if (state.outer_library_base) {
                                                state.outer_library_call_address = 0x20112;
                                                state.outer_helper_next_address = 0x20112;
                                                if (graphics && *state.outer_a2 == 0x1ffe6
                                                    && state.outer_library_base
                                                    && matches(0x20112, 30,
                                                        "fe7591e6660646cc6e1d57ea37a3b4d089b5f7e8652c98320429bb5f7571f3ab")) {
                                                    const auto source = staged_memory.read_linear_range(0x201c4, 8);
                                                    const auto expected = original_stage_bytes.subspan(
                                                        0x201c4 - stage_destination, 8);
                                                    if (source && std::equal(source->begin(), source->end(), expected.begin())
                                                        && deuteros_amiga_sprite_bound_words(*source)
                                                        && graphics->reenter_title_change_sprite(
                                                            state.outer_a1, *state.outer_a2,
                                                            *state.outer_library_base, staged_memory)) {
                                                        NativeRuntimeEffectBatch copy{
                                                            "deuteros-amiga-outer-tail-copy-"
                                                                + std::to_string(checkpoint_.generation)
                                                                + "-" + std::to_string(trace_sequence), true, {}};
                                                        constexpr std::array<std::uint32_t, 4> destinations{
                                                            0x1ffca, 0x1ffcc, 0x1ffd0, 0x1ffd2};
                                                        const auto bounds = *deuteros_amiga_sprite_bound_words(*source);
                                                        for (std::size_t i = 0; i < bounds.size(); ++i) {
                                                            const auto word = bounds[i];
                                                            copy.effects.push_back({i + 1,
                                                                {NativeRuntimeAddressSpace::linear, std::nullopt, destinations[i]},
                                                                MemoryTransferElementWidth::word,
                                                                NativeRuntimeByteOrder::big_endian, word});
                                                        }
                                                        for (const auto address : {0x1ee12U, 0x1ee10U})
                                                            copy.effects.push_back({copy.effects.size() + 1,
                                                                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                                                                MemoryTransferElementWidth::word,
                                                                NativeRuntimeByteOrder::big_endian, 0xffff});
                                                        if (staged_memory.apply(copy).accepted) {
                                                            state.outer_change_sprite_prefix_applied = true;
                                                            state.outer_helper_next_address = 0x20118;
                                                            if (matches(0x20118, 164,
                                                                "78a8b9a6f6b00e1fd5682913957e4994e670dc6d7b429343cbf169b25925a08f")) {
                                                                const auto word_at = [&](const std::uint32_t address)
                                                                    -> std::optional<std::uint16_t> {
                                                                    const auto bytes = staged_memory.read_linear_range(address, 2);
                                                                    if (!bytes) return std::nullopt;
                                                                    return decode_word(*bytes);
                                                                };
                                                                for (unsigned pass = 0; pass < 2; ++pass) {
                                                                if (pass == 1) {
                                                                    if (!matches(0x201c8, 0x56,
                                                                        "f7d4c2a6e95c56962c32d57b29b56d1df0b8cb5ef2f0774d5d533f70368c5c5f")) break;
                                                                    if (!staged_memory.apply({
                                                                        "deuteros-amiga-outer-positive-delta-" + std::to_string(trace_sequence), true, {
                                                                        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ee12}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1},
                                                                        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ee10}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1},
                                                                    }}).accepted) break;
                                                                }
                                                                const auto x = word_at(0x1ffc8), y = word_at(0x1ffce);
                                                                const auto dx = word_at(0x1ee10), dy = word_at(0x1ee12);
                                                                const auto xl = word_at(0x1ffca), xu = word_at(0x1ffcc);
                                                                const auto yl = word_at(0x1ffd0), yu = word_at(0x1ffd2);
                                                                if (x && y && dx && dy && xl && xu && yl && yu) {
                                                                    const auto select = [](const std::uint16_t current,
                                                                        const std::uint16_t delta, const std::uint16_t lower,
                                                                        const std::uint16_t upper) {
                                                                        const auto sum = static_cast<std::uint16_t>(current + delta);
                                                                        if (static_cast<std::int16_t>(delta) < 0)
                                                                            return static_cast<std::int16_t>(sum) < 0 || sum < lower
                                                                                ? lower : sum;
                                                                        return sum < upper ? sum : upper;
                                                                    };
                                                                    const auto sx = select(*x, *dx, *xl, *xu);
                                                                    const auto sy = select(*y, *dy, *yl, *yu);
                                                                    const auto base = read_pointer(0x12fec);
                                                                    if (staged_memory.apply({
                                                                            "deuteros-amiga-outer-position-"
                                                                            + std::to_string(checkpoint_.generation)
                                                                            + "-" + std::to_string(trace_sequence) + "-" + std::to_string(pass), true, {
                                                                        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
                                                                            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, sx},
                                                                        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
                                                                            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, sy},
                                                                    }}).accepted) {
                                                                        state.outer_selected_position = {{sx, sy}};
                                                                        state.outer_move_d0 = static_cast<std::uint16_t>(sx - 0x10U) >> 1U;
                                                                        state.outer_move_d1 = static_cast<std::uint16_t>(sy - 6U);
                                                                        state.outer_move_library_base = base;
                                                                        state.outer_helper_next_address = base ? 0x201b6 : 0x201b0;
                                                                        if (graphics && base
                                                                            && matches(0x201b6, 4,
                                                                                "ceabdeff5d3b2a44063fd63bb08282bf7f39a2902e1103dd9d98ea06b77617f5")
                                                                            && graphics->reenter_title_move_sprite(
                                                                                state.outer_a0, state.outer_a1,
                                                                                state.outer_move_d0, state.outer_move_d1,
                                                                                *base, staged_memory)) {
                                                                            try {
                                                                                graphics->advance_title_sprite_control_eon(staged_memory);
                                                                                const bool list_updated = graphics->advance_title_sprite_list_eon(staged_memory);
                                                                                state.outer_helper_next_address = list_updated ? 0xfceede : 0xfceed0;
                                                                                if (pass == 1) state.outer_positive_step_completed = true;
                                                                                if (!list_updated) break;
                                                                            } catch (const std::exception& error) {
                                                                                return reject_result(error.what());
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                                }
                                                                const auto final_base = read_pointer(0x12fec);
                                                                if (state.outer_positive_step_completed && graphics && final_base
                                                                    && matches(0x200dc, 30, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
                                                                    && graphics->reenter_title_change_sprite(state.outer_a1, *state.outer_a2, *final_base, staged_memory)
                                                                    && graphics->reenter_title_move_sprite(state.outer_a0, state.outer_a1,
                                                                        graphics->checkpoint().title_sprite_x,
                                                                        graphics->checkpoint().title_sprite_y, *final_base, staged_memory)) {
                                                                    try {
                                                                        graphics->advance_title_sprite_control_eon(staged_memory);
                                                                        if (graphics->advance_title_sprite_list_eon(staged_memory)) {
                                                                            state.outer_final_change_sprite_completed = true;
                                                                            state.outer_helper_next_address = 0x2021a;
                                                                            // The saved A0 is restored before RTS to the
                                                                            // verified $36a8c caller's $36a92 continuation.
                                                                            if (matches(0x36a8c, 0x16,
                                                                                "7664edfb827d2eef6b6b094ce0be56f47b9fe946bd7b273bb99302a07ef5f2c0")
                                                                                && matches(0x2021a, 4,
                                                                                "7abfb904cbd3af3d8cdf7685cf314e5f92cfb9cd1a9e72899967c7856d866b8f")) {
                                                                                state.outer_helper_next_address = 0x36a92;
                                                                                const auto pointer = read_pointer(0x1301a);
                                                                                if (pointer && !(*pointer & 1U)) {
                                                                                    state.outer_return_word_pointer = *pointer;
                                                                                    state.outer_helper_next_address = 0x36a98;
                                                                                    const auto bytes = staged_memory.read_linear_range(*pointer, 2);
                                                                                    if (bytes) {
                                                                                        const auto value = decode_word(*bytes);
                                                                                        state.outer_return_word = value;
                                                                                        state.outer_return_bit_set = (value & 2U) != 0;
                                                                                        state.outer_helper_next_address = state.outer_return_bit_set ? 0x36aa2 : 0x36aa0;
                                                                                        if (!state.outer_return_bit_set
                                                                                            && state.outer_indirect_target == 0x36a8c
                                                                                            && state.outer_indirect_return_address == 0x223de
                                                                                            && matches(0x223da, 0x16,
                                                                                                "1b3b3941756c4ca01015361f36286984a7b63f18638b0f69a404509eee300127")) {
                                                                                            // RTS from the admitted JSR (A0) returns to
                                                                                            // the outer caller, which next calls $20aa6.
                                                                                            state.outer_indirect_return_completed = true;
                                                                                            state.outer_helper_next_address = 0x223de;
                                                                                            if (matches(0x20aa6, 0x16,
                                                                                                "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")) {
                                                                                                const auto mode = staged_memory.read_linear_range(0x1be86, 1);
                                                                                                state.outer_helper_next_address = mode
                                                                                                    ? ((*mode)[0] ? 0x20abc : 0x1fb9a)
                                                                                                    : 0x20aaa;
                                                                                                if (mode && !(*mode)[0]
                                    && matches(0x1fb9a, 0x18,
                                        "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")) {
                                                                                                    const auto table = read_pointer(0x1f97c);
                                                                                                    if (table) {
                                                                                                        const auto offset = staged_memory.read_linear_range(*table + 0x158U, 2);
                                                                                                        if (offset) {
                                                                                                            const auto target = static_cast<std::int64_t>(*table)
                                                                                                                + static_cast<std::int16_t>(decode_word(*offset));
                                                                                                            if (target >= 0 && target <= 0xffffff) {
                                                                                                                state.outer_dispatch_target = static_cast<std::uint32_t>(target);
                                                                                                                state.outer_helper_next_address = 0x1fbaa;
                                                // The selected copy owns the table word. Its
                                                // destination is a byte stream, so odd addresses
                                                // are valid. Admit the ordinary-character route
                                                // only when the live stream and interpreter match.
                                                const auto stream = staged_memory.read_linear_range(0x23ef7, 16);
                                                const auto interpreter = staged_memory.read_linear_range(0x1fa00, 236);
                                                state.outer_dispatch_stream_sha256 =
                                                    stream ? to_hex(sha256(*stream)) : "unowned";
                                                state.outer_dispatch_interpreter_sha256 =
                                                    interpreter ? to_hex(sha256(*interpreter)) : "unowned";
                                                if (state.outer_dispatch_target == 0x23ef7
                                                    && stream && to_hex(sha256(*stream))
                                                        == "07418235f6c24466fb00c893a51c9facfc4fc382f87e670f3fe765e6671f81bb"
                                                    && interpreter && to_hex(sha256(*interpreter))
                                                        == "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef") {
                                                    const auto opcode = staged_memory.read_linear_range(0x23ef7, 1);
                                                    if (opcode && (*opcode)[0] == 0x75) {
                                                        state.outer_dispatch_opcode = (*opcode)[0];
                                                        state.outer_dispatch_next_helper = 0x1fbe6;
                                                    }
                                                }
                                                                                                            }
                                                                                                        }
                                                                                                    }
                                                                                                }
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    } catch (const std::exception& error) { return reject_result(error.what()); }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (step.custom_register_write) {
        if (step.custom_register_write->first != 0xdff180U
            || (step.custom_register_write->second & 0xf000U) != 0)
            return reject_result("Deuteros title response loop produced an unsupported COLOR00 write");
        staged_service.checkpoint_.eon_color00_rgb4 = step.custom_register_write->second;
        ++staged_service.checkpoint_.title_loop_custom_write_count;
    }
    memory = std::move(staged_memory);
    *this = std::move(staged_service);
    if (original_graphics) *original_graphics = std::move(*staged_graphics);
    consumed.checkpoint = checkpoint_;
    consumed.title_loop_step = step;
    return consumed;
}

} // namespace eon
