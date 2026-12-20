#include "engine/deuteros_amiga_response_queue_eon_compatibility_service.hpp"

#include <array>
#include <cassert>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

eon::DeuterosAmigaTitleResponseQueueProfile profile() {
    eon::DeuterosAmigaTitleResponseQueueProfile value;
    value.entry_address = 0x1f230;
    value.pending_word_address = 0x1eed6;
    value.wait_branch_address = 0x1f230;
    value.empty_branch_address = 0x1f258;
    value.return_address = 0x1f258;
    value.byte_region_address = 0x1eec0;
    value.shift_initial_loop_counter = 0x13;
    value.shift_byte_count = 20;
    value.sha256 = std::string(
        eon::DeuterosAmigaResponseQueueEonCompatibilityService::helper_sha256);
    return value;
}

eon::DeuterosAmigaResponseQueueCallEvidence call(
    const std::uint64_t generation, const std::uint64_t sequence,
    const std::uint32_t address, const std::uint32_t return_address) {
    return {generation, sequence, address, 0x1f238, return_address,
        std::string(eon::DeuterosAmigaResponseQueueEonCompatibilityService::caller_sha256)};
}

void seed(eon::NativeRuntimeMemory& memory, const std::uint16_t pending) {
    std::vector<eon::NativeRuntimeWriteEffect> effects;
    effects.reserve(22);
    for (std::size_t i = 0; i < 21; ++i) {
        effects.push_back({i + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eec0U + i},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            static_cast<std::uint8_t>(0x30U + i)});
    }
    effects.push_back({22,
        {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eed6},
        eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian,
        pending});
    assert(memory.apply({"seed-response-queue", true, std::move(effects)}).accepted);
}

std::uint16_t word(const eon::NativeRuntimeMemory& memory, const std::uint32_t address) {
    const auto bytes = memory.read_linear_range(address, 2);
    assert(bytes);
    return static_cast<std::uint16_t>(((*bytes)[0] << 8U) | (*bytes)[1]);
}

bool unchanged(const eon::NativeRuntimeMemoryCheckpoint& left,
               const eon::NativeRuntimeMemoryCheckpoint& right) {
    return left.initialized_bytes == right.initialized_bytes
        && left.applied_batch_count == right.applied_batch_count
        && left.checksum == right.checksum;
}

} // namespace

int main() {
    using namespace eon;
    // Distinct synthetic words make a skipped source word observable.
    constexpr std::array<std::uint8_t, 8> bounds_source{1, 2, 3, 4, 5, 6, 7, 8};
    const auto bounds = deuteros_amiga_sprite_bound_words(bounds_source);
    assert(bounds && (*bounds == std::array<std::uint16_t, 4>{0x0102, 0x0304, 0x0506, 0x0708}));
    assert(!deuteros_amiga_sprite_bound_words(std::span(bounds_source).first(7)));
    bool bad_profile_rejected = false;
    auto bad_profile = profile();
    bad_profile.sha256 = std::string(64, '0');
    try {
        (void)DeuterosAmigaResponseQueueEonCompatibilityService(1, bad_profile);
    } catch (const std::invalid_argument&) {
        bad_profile_rejected = true;
    }
    assert(bad_profile_rejected);

    DeuterosAmigaResponseQueueEonCompatibilityService service(17, profile());

    // Empty count is the original zero-return branch: no queue bytes need to
    // be present and runtime memory is left byte-for-byte unchanged.
    NativeRuntimeMemory empty_memory;
    assert(empty_memory.apply({"seed-empty-count", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eed6},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto empty_before = empty_memory.checkpoint();
    const auto empty = service.consume(call(17, 1, 0x40638, 0x4063e), empty_memory);
    assert(empty.accepted && empty.error.empty()
        && empty.disposition == DeuterosAmigaResponseQueueEonDisposition::returned_empty
        && empty.response_low_byte == 0
        && empty.pending_count_before == 0 && empty.pending_count_after == 0
        && empty.return_address == 0x4063e);
    assert(unchanged(empty_memory.checkpoint(), empty_before));

    NativeRuntimeMemory memory;
    seed(memory, 2);
    const auto first = service.consume(call(17, 2, 0x40662, 0x40668), memory);
    assert(first.accepted && first.disposition
        == DeuterosAmigaResponseQueueEonDisposition::returned_byte
        && first.response_low_byte == 0x30
        && first.pending_count_before == 2 && first.pending_count_after == 1
        && first.return_address == 0x40668);
    const auto shifted = memory.read_linear_range(0x1eec0, 21);
    assert(shifted && (*shifted)[0] == 0x31 && (*shifted)[19] == 0x44
        && (*shifted)[20] == 0x44);
    assert(word(memory, 0x1eed6) == 1);

    const auto second = service.consume(call(17, 3, 0x407b4, 0x407ba), memory);
    assert(second.accepted && second.response_low_byte == 0x31
        && second.pending_count_before == 1 && second.pending_count_after == 0
        && second.return_address == 0x407ba);
    assert(word(memory, 0x1eed6) == 0);

    const auto after_valid = memory.checkpoint();
    const auto wrong_caller = service.consume(call(17, 4, 0x40639, 0x4063f), memory);
    assert(!wrong_caller.accepted && !wrong_caller.error.empty());
    assert(unchanged(memory.checkpoint(), after_valid));

    auto wrong_hash = call(17, 4, 0x40638, 0x4063e);
    wrong_hash.caller_sha256 =
        "0000000000000000000000000000000000000000000000000000000000000000";
    assert(!service.consume(wrong_hash, memory).accepted);
    auto wrong_target = call(17, 4, 0x40638, 0x4063e);
    wrong_target.call_target = 0x1f230;
    assert(!service.consume(wrong_target, memory).accepted);
    auto wrong_generation = call(18, 4, 0x40638, 0x4063e);
    assert(!service.consume(wrong_generation, memory).accepted);
    assert(unchanged(memory.checkpoint(), after_valid));

    NativeRuntimeMemory unowned_queue;
    assert(unowned_queue.apply({"seed-count-only", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eed6},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    const auto unowned_before = unowned_queue.checkpoint();
    const auto missing = service.consume(call(17, 4, 0x40638, 0x4063e), unowned_queue);
    assert(!missing.accepted && !missing.error.empty());
    assert(unchanged(unowned_queue.checkpoint(), unowned_before));

    // Replayed trace sequence is rejected without changing state.
    const auto before_replay = memory.checkpoint();
    assert(!service.consume(call(17, 3, 0x40638, 0x4063e), memory).accepted);
    assert(unchanged(memory.checkpoint(), before_replay));
    return 0;
}
