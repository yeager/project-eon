#include "engine/millennium_dos_title_timer_eon_compatibility_service.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr std::uint16_t segment = 0x5050;

eon::NativeRuntimeLocation loc(const std::uint16_t offset) {
    return {eon::NativeRuntimeAddressSpace::dos_segmented, segment, offset};
}

void seed(eon::NativeRuntimeMemory& memory, const std::uint16_t counter,
          const std::uint16_t threshold, const std::uint8_t alternate,
          const std::uint8_t title_flag, const std::uint16_t callback,
          const std::uint16_t alternate_counter = 0,
          const std::uint16_t alternate_cycle = 0) {
    using namespace eon;
    const auto byte = [&](const std::size_t order, const std::uint16_t address,
                          const std::uint8_t value) {
        return NativeRuntimeWriteEffect{order, loc(address),
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            value};
    };
    const auto word = [&](const std::size_t order, const std::uint16_t address,
                          const std::uint16_t value) {
        return NativeRuntimeWriteEffect{order, loc(address),
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            value};
    };
    assert(memory.apply({"seed-title-timer", true, {
        word(1, 0x1181, counter), word(2, 0x1183, threshold),
        byte(3, 0x118d, alternate), byte(4, 0x0109, title_flag),
        word(5, 0x1185, callback), byte(6, 0x10da, 0x7f),
        word(7, 0x1189, alternate_counter), word(8, 0x118b, alternate_cycle),
    }}).accepted);
}

std::uint16_t word(const eon::NativeRuntimeMemory& memory,
                   const std::uint16_t address) {
    const auto low = memory.read_byte(loc(address));
    const auto high = memory.read_byte(loc(static_cast<std::uint16_t>(address + 1U)));
    assert(low && high);
    return static_cast<std::uint16_t>(*low | (static_cast<std::uint16_t>(*high) << 8U));
}

bool unchanged(const eon::NativeRuntimeMemoryCheckpoint& left,
               const eon::NativeRuntimeMemoryCheckpoint& right) {
    return left.initialized_bytes == right.initialized_bytes
        && left.applied_batch_count == right.applied_batch_count
        && left.checksum == right.checksum;
}

} // namespace

int main(int argc, char** argv) {
    using namespace eon;
    assert(argc == 2);
    const std::filesystem::path title_path(argv[1]);
    if (!std::filesystem::is_regular_file(title_path)) {
        std::cout << "SKIP: exact English Millennium DOS TITLES.EXE is unavailable\n";
        return 77;
    }
    std::ifstream input(title_path, std::ios::binary);
    const std::vector<std::uint8_t> titles(
        (std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    assert(titles.size() == 7'022);

    // Verify the exact full-image and local code hash admission, then restore
    // one byte to preserve the genuine fixture for the executions below.
    auto tampered = titles;
    tampered[0] ^= 1U;
    bool image_rejected = false;
    try {
        (void)MillenniumDosTitleTimerEonCompatibilityService(7, segment, tampered);
    } catch (const std::invalid_argument&) {
        image_rejected = true;
    }
    assert(image_rejected);
    tampered = titles;
    tampered[0x11d8 - 0x100] ^= 1U;
    image_rejected = false;
    try {
        (void)MillenniumDosTitleTimerEonCompatibilityService(7, segment, tampered);
    } catch (const std::invalid_argument&) {
        image_rejected = true;
    }
    assert(image_rejected);
    tampered = titles;
    tampered[0x1178 - 0x100] ^= 1U;
    image_rejected = false;
    try {
        (void)MillenniumDosTitleTimerEonCompatibilityService(7, segment, tampered);
    } catch (const std::invalid_argument&) {
        image_rejected = true;
    }
    assert(image_rejected);

    bool bad_generation_rejected = false;
    try {
        (void)MillenniumDosTitleTimerEonCompatibilityService(0, segment, titles);
    } catch (const std::invalid_argument&) {
        bad_generation_rejected = true;
    }
    assert(bad_generation_rejected);

    MillenniumDosTitleTimerEonCompatibilityService service(7, segment, titles);
    NativeRuntimeMemory memory;
    seed(memory, 4, 20, 0, 1, 0x1178);
    const auto ordinary = service.tick(7, segment, 1, memory);
    assert(ordinary.accepted && ordinary.branch == MillenniumDosTitleTimerBranch::below_threshold);
    assert(word(memory, 0x1181) == 5 && *memory.read_byte(loc(0x10da)) == 1);
    assert(ordinary.effects.fully_admitted && ordinary.effects.effects.size() == 2);

    NativeRuntimeMemory callback_memory;
    seed(callback_memory, 19, 20, 0, 0, 0x1178);
    const auto callback_before = callback_memory.checkpoint();
    const auto rollover = service.tick(7, segment, 2, callback_memory);
    assert(rollover.accepted && rollover.branch
        == MillenniumDosTitleTimerBranch::callback_rollover);
    assert(word(callback_memory, 0x1181) == 0);
    assert(*callback_memory.read_byte(loc(0x10da)) == 0x7f);
    assert(rollover.effects.effects.size() == 1);
    assert(callback_before.initialized_bytes.size()
        == callback_memory.checkpoint().initialized_bytes.size());

    NativeRuntimeMemory alternate_memory;
    seed(alternate_memory, 0xffff, 0, 1, 1, 0x1178, 0xffff, 0x00ff);
    const auto alternate = service.tick(7, segment, 3, alternate_memory);
    assert(alternate.accepted && alternate.branch
        == MillenniumDosTitleTimerBranch::alternate_rollover);
    assert(word(alternate_memory, 0x1181) == 0);
    assert(word(alternate_memory, 0x1189) == 0);
    assert(word(alternate_memory, 0x118b) == 0x0100);

    NativeRuntimeMemory high_cycle_memory;
    seed(high_cycle_memory, 2, 3, 1, 1, 0x1178, 41, 0x0203);
    const auto high_cycle = service.tick(7, segment, 4, high_cycle_memory);
    assert(high_cycle.accepted && high_cycle.branch
        == MillenniumDosTitleTimerBranch::alternate_rollover);
    assert(word(high_cycle_memory, 0x1189) == 42);
    assert(word(high_cycle_memory, 0x118b) == 0x0203);
    assert(high_cycle.effects.effects.size() == 2);

    const auto before_bad_sequence = memory.checkpoint();
    assert(!service.tick(7, segment, 6, memory).accepted);
    assert(!service.tick(8, segment, 5, memory).accepted);
    assert(!service.tick(7, static_cast<std::uint16_t>(segment + 1U), 5, memory).accepted);
    assert(unchanged(memory.checkpoint(), before_bad_sequence));

    // Rebuild a sparse memory image with the required callback pointer byte
    // missing, proving the service does not fill unowned state.
    NativeRuntimeMemory unowned;
    assert(unowned.apply({"seed-unowned-timer", true, {
        {1, loc(0x1181), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 1},
    }}).accepted);
    const auto before_missing = unowned.checkpoint();
    assert(!service.tick(7, segment, 5, unowned).accepted);
    assert(unchanged(unowned.checkpoint(), before_missing));

    NativeRuntimeMemory wrong_callback;
    seed(wrong_callback, 1, 10, 0, 1, 0x1234);
    const auto before_callback = wrong_callback.checkpoint();
    assert(!service.tick(7, segment, 5, wrong_callback).accepted);
    assert(unchanged(wrong_callback.checkpoint(), before_callback));

    // The alternate rollover requires both words before emitting any effect.
    NativeRuntimeMemory sparse_alt;
    assert(sparse_alt.apply({"seed-sparse-alternate", true, {
        {1, loc(0x1181), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 9},
        {2, loc(0x1183), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 10},
        {3, loc(0x118d), MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 1},
        {4, loc(0x0109), MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 1},
        {5, loc(0x1185), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x1178},
    }}).accepted);
    const auto before_sparse_alt = sparse_alt.checkpoint();
    assert(!service.tick(7, segment, 5, sparse_alt).accepted);
    assert(unchanged(sparse_alt.checkpoint(), before_sparse_alt));

    NativeRuntimeMemory exhausted;
    seed(exhausted, 0, 0xffff, 0, 1, 0x1178);
    auto fail_apply = NativeRuntimeEffectBatch{"millennium-dos-title-timer-7-5", true,
        {{1, loc(0x1181), MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0}}};
    assert(exhausted.apply(fail_apply).accepted);
    // Sequence 1's unique batch id is already consumed; failed apply leaves
    // the service checkpoint and timer state unchanged.
    const auto before_exhausted = exhausted.checkpoint();
    assert(!service.tick(7, segment, 5, exhausted).accepted);
    assert(unchanged(exhausted.checkpoint(), before_exhausted));
}
