#pragma once

#include "engine/deuteros_atari_intro_dispatch.hpp"
#include "data/deuteros_atari_boot.hpp"
#include <algorithm>

namespace eon {

// MOVEA.L consumes the caller's source pointer. The routine then pushes
// $1e00 itself, and RTS consumes that same longword after the copy.
struct DeuterosAtariIntroCopyStack {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t sp = 0, source = 0, destination = 0;
    bool stack_owned = false, destination_owned = false;
};

struct DeuterosAtariIntroCopyReturn {
    std::uint64_t generation, sequence;
    std::uint32_t sp, a0, a1, d0, next_address;
};

// Model the successful $48ac8..$48adc copy. XBIOS 8's nine sectors are
// read from the verified original in place under an explicit Eon policy.
// The return target is the destination address pushed by the source routine.
[[nodiscard]] inline std::optional<DeuterosAtariIntroCopyReturn>
copy_deuteros_atari_intro_stage(std::span<const std::uint8_t> disk_image,
    std::span<const std::uint8_t> state1, const DeuterosAtariRawRangeLoadPlan& plan,
    const DeuterosAtariIntroReadBranch& branch, const DeuterosAtariIntroCopyStack& stack,
    std::span<std::uint8_t> destination) {
    constexpr std::size_t count = 0x1200;
    if (disk_image.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk_image)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
        || plan.source_offset != 0x55800 || plan.destination != 0xb000
        || plan.byte_count != 0x5e400 || state1.size() != plan.byte_count
        || to_hex(sha256(state1.subspan(0x48ac8, 0x16))) !=
            "f1849be3570bd202b8d0f0bc9cac2e7dd300e144d4929d03458826233f56fb4f"
        || !branch.generation || branch.error_branch || branch.next_relative_offset != 0x48ac8
        || branch.a6 != 0x71200 || branch.d5 != 0xffff || branch.d6 != 3
        || stack.generation != branch.generation || stack.sequence <= branch.sequence
        || !stack.stack_owned || !stack.destination_owned || stack.sp != branch.sp
        || (stack.sp & 1U) || stack.sp > 0xfffff8U || stack.source != 0x70000
        || stack.destination != 0x1e00 || destination.size() < count)
        return std::nullopt;
    const DeuterosAtariDisk disk(disk_image);
    const auto source = disk.read_sectors(2, 0, 1, 9);
    if (source.size() != count || to_hex(sha256(source)) !=
        "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7") return std::nullopt;
    std::copy(source.begin(), source.end(), destination.begin());
    return DeuterosAtariIntroCopyReturn{branch.generation, stack.sequence, stack.sp + 4U,
        0x71200, 0x3000, 0xffff, 0x1e00};
}

} // namespace eon
