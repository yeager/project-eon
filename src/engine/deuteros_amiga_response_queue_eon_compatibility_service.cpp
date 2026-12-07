#include "engine/deuteros_amiga_response_queue_eon_compatibility_service.hpp"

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
    NativeRuntimeMemory& memory) {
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
    if (step.custom_register_write) {
        if (step.custom_register_write->first != 0xdff180U
            || (step.custom_register_write->second & 0xf000U) != 0)
            return reject_result("Deuteros title response loop produced an unsupported COLOR00 write");
        staged_service.checkpoint_.eon_color00_rgb4 = step.custom_register_write->second;
        ++staged_service.checkpoint_.title_loop_custom_write_count;
    }
    memory = std::move(staged_memory);
    *this = std::move(staged_service);
    consumed.checkpoint = checkpoint_;
    consumed.title_loop_step = step;
    return consumed;
}

} // namespace eon
